//==============================================================================
// File: core/crawlengine.cpp
// Description:
// Implements the multithreaded crawler engine that schedules URLs, downloads
// pages, extracts links, filters content, and aggregates statistics.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <thread>
#include <unordered_map>

// Project headers
#include "core/crawlengine.h"
#include "core/htmlparser.h"
#include "platform/httpfetch.h"
#include "support/contenthash.h"
#include "support/stopwatch.h"
#include "support/texttools.h"
#include "support/urltools.h"

namespace webspider {

namespace {

//==============================================================================
// Function: matches_host_rule
// Description:
// Checks whether a normalized host matches a normalized rule, optionally
// allowing subdomain matches.
//==============================================================================
bool matches_host_rule(
    std::string_view host,
    std::string_view rule,
    bool allow_subdomains) {
    if (host == rule) {
        return true;
    }

    if (!allow_subdomains || host.size() <= rule.size()) {
        return false;
    }

    const std::size_t suffix_offset = host.size() - rule.size();
    return host.substr(suffix_offset) == rule && host[suffix_offset - 1U] == '.';
}

//==============================================================================
// Function: matches_any_host_rule
// Description:
// Checks whether a normalized host matches any rule from the supplied rule
// list.
//==============================================================================
bool matches_any_host_rule(
    std::string_view host,
    const std::vector<std::string>& rules,
    bool allow_subdomains) {
    for (const std::string& rule : rules) {
        if (matches_host_rule(host, rule, allow_subdomains)) {
            return true;
        }
    }

    return false;
}

}  // namespace

//==============================================================================
// Function: WebSpider::WebSpider
// Description:
// Stores the runtime settings, filter configuration, and optional callback
// hooks that will be reused for the next crawl session.
//==============================================================================
WebSpider::WebSpider(CrawlSettings settings, ContentFilter filter, CrawlHooks hooks)
    : settings_(std::move(settings)), filter_(std::move(filter)), hooks_(std::move(hooks)) {
}

//==============================================================================
// Function: WebSpider::crawl
// Description:
// Convenience overload that runs the crawler from a single seed URL.
//==============================================================================
EngineResult WebSpider::crawl(std::string_view seed_url) {
    return crawl(std::vector<std::string>{std::string(seed_url)});
}

//==============================================================================
// Function: WebSpider::crawl
// Description:
// Normalizes the supplied seed URLs, resets crawler state, starts worker
// threads, waits for completion, and returns the aggregated crawl result.
//==============================================================================
EngineResult WebSpider::crawl(const std::vector<std::string>& seed_urls) {
    EngineResult result;

    // Reset all mutable state because the same crawler instance can be reused.
    reset_state();

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        running_ = true;

        // Normalize and schedule every valid seed URL before starting the workers.
        for (const std::string& seed_url : seed_urls) {
            const std::string normalized_seed = support::normalize_url(seed_url);
            if (!support::is_supported_url(normalized_seed)) {
                continue;
            }

            enqueue_task_locked(normalized_seed, 0);
        }

        // Complete immediately when no valid seed URLs survived normalization.
        if (pending_tasks_.empty()) {
            shutdown_requested_ = true;
            running_ = false;
        }
    }

    if (!shutdown_requested_) {
        // Launch the worker pool and track total crawl time from this moment forward.
        support::Stopwatch stopwatch;
        const std::size_t worker_count = std::max<std::size_t>(1U, settings_.worker_count);
        std::vector<std::jthread> workers;
        workers.reserve(worker_count);
        for (std::size_t index = 0; index < worker_count; ++index) {
            workers.emplace_back([this] { worker_loop(); });
        }

        {
            // Wake the workers, then wait until the last one signals crawl completion.
            std::unique_lock<std::mutex> lock(state_mutex_);
            queue_cv_.notify_all();
            completion_cv_.wait(lock, [this] { return shutdown_requested_; });

            // Snapshot the result state while still holding the mutex so the copy is consistent.
            result.pages = results_;
            result.metrics = metrics_;
            result.cancelled = cancel_requested_;
            running_ = false;
        }

        // Compute the final derived statistics after the worker pool has fully quiesced.
        result.elapsed_ms = stopwatch.elapsed_ms();
        result.top_words = build_top_words();
        return result;
    }

    // Return an empty result when no valid seeds were accepted.
    result.cancelled = false;
    result.elapsed_ms = 0;
    result.top_words = {};
    return result;
}

//==============================================================================
// Function: WebSpider::cancel
// Description:
// Requests cancellation of the active crawl, discards queued work, and wakes
// any worker threads blocked on the task queue.
//==============================================================================
void WebSpider::cancel() {
    std::lock_guard<std::mutex> lock(state_mutex_);
    if (!running_) {
        return;
    }

    // Mark the crawl as cancelled and discard any queued work that has not started yet.
    cancel_requested_ = true;
    pending_tasks_ = {};

    if (active_workers_ == 0U) {
        shutdown_requested_ = true;
        running_ = false;
        completion_cv_.notify_one();
    }

    queue_cv_.notify_all();
}

//==============================================================================
// Function: WebSpider::is_running
// Description:
// Reports whether a crawl session is currently active.
//==============================================================================
bool WebSpider::is_running() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return running_;
}

//==============================================================================
// Function: WebSpider::reset_state
// Description:
// Clears all shared crawler state so a new crawl begins from an empty queue and
// zeroed metrics.
//==============================================================================
void WebSpider::reset_state() {
    std::lock_guard<std::mutex> lock(state_mutex_);
    pending_tasks_ = {};
    known_urls_.clear();
    known_page_hashes_.clear();
    results_.clear();
    metrics_ = {};
    active_workers_ = 0;
    shutdown_requested_ = false;
    cancel_requested_ = false;
    running_ = false;
}

//==============================================================================
// Function: WebSpider::enqueue_task_locked
// Description:
// Schedules a normalized URL when it passes depth, scope, keyword filters,
// custom callbacks, deduplication, and queue-size limits.
//==============================================================================
bool WebSpider::enqueue_task_locked(const std::string& normalized_url, std::size_t depth) {
    if (cancel_requested_) {
        return false;
    }
    if (depth > settings_.max_depth) {
        return false;
    }
    if (!filter_.allows_task_url(normalized_url)) {
        return false;
    }
    if (!allows_scope_url(normalized_url)) {
        ++metrics_.scope_rejections;
        return false;
    }

    const CrawlTask task{normalized_url, depth};
    if (hooks_.should_queue_task && !hooks_.should_queue_task(task)) {
        ++metrics_.callback_rejections;
        return false;
    }

    if (!known_urls_.insert(normalized_url).second) {
        return false;
    }
    if (known_urls_.size() > settings_.max_pages) {
        known_urls_.erase(normalized_url);
        return false;
    }

    pending_tasks_.push(task);
    ++metrics_.scheduled_urls;
    queue_cv_.notify_one();
    return true;
}

//==============================================================================
// Function: WebSpider::allows_scope_url
// Description:
// Checks whether a normalized URL is permitted by the configured crawl scope.
//==============================================================================
bool WebSpider::allows_scope_url(std::string_view normalized_url) const {
    const std::string host = support::extract_url_host(normalized_url);
    if (host.empty()) {
        return false;
    }
    if (!settings_.scope.blocked_hosts.empty() &&
        matches_any_host_rule(host, settings_.scope.blocked_hosts, settings_.scope.allow_subdomains)) {
        return false;
    }
    if (!settings_.scope.allowed_hosts.empty() &&
        !matches_any_host_rule(host, settings_.scope.allowed_hosts, settings_.scope.allow_subdomains)) {
        return false;
    }
    if (settings_.scope.stay_within_seed_hosts &&
        !matches_any_host_rule(host, settings_.seed_hosts, settings_.scope.allow_subdomains)) {
        return false;
    }
    return true;
}

//==============================================================================
// Function: WebSpider::worker_loop
// Description:
// Waits for queued tasks, processes them with a thread-local HTTP client, and
// coordinates graceful crawl shutdown once all work is complete.
//==============================================================================
void WebSpider::worker_loop() {
    HttpClient client(settings_.http);

    while (true) {
        CrawlTask task;
        {
            std::unique_lock<std::mutex> lock(state_mutex_);
            queue_cv_.wait(lock, [this] {
                return shutdown_requested_ || cancel_requested_ || !pending_tasks_.empty();
            });

            if ((shutdown_requested_ || cancel_requested_) && pending_tasks_.empty()) {
                return;
            }

            task = pending_tasks_.front();
            pending_tasks_.pop();
            ++active_workers_;
        }

        process_task(task, client);

        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            --active_workers_;
            if ((cancel_requested_ && active_workers_ == 0U && pending_tasks_.empty()) ||
                (pending_tasks_.empty() && active_workers_ == 0U)) {
                shutdown_requested_ = true;
                running_ = false;
                queue_cv_.notify_all();
                completion_cv_.notify_one();
            }
        }
    }
}

//==============================================================================
// Function: WebSpider::process_task
// Description:
// Downloads a page, extracts text and links, applies filtering, updates
// deduplication state, and stores accepted results.
//==============================================================================
void WebSpider::process_task(const CrawlTask& task, HttpClient& client) {
    notify_task_started(task);

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        if (cancel_requested_) {
            return;
        }
    }

    support::Stopwatch stopwatch;
    std::string effective_url;
    const auto html = client.download(task.url, &effective_url);
    if (!html || html->empty()) {
        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            ++metrics_.failed_requests;
        }
        notify_error(task, "Unable to download the requested URL.");
        return;
    }

    const std::string normalized_effective_url = support::normalize_url(
        effective_url.empty() ? task.url : effective_url);
    if (normalized_effective_url.empty() || !allows_scope_url(normalized_effective_url)) {
        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            ++metrics_.scope_rejections;
        }
        notify_error(task, "The resolved URL is outside the configured crawl scope.");
        return;
    }

    const std::string text_body = html_to_text(*html);
    const std::uint64_t page_hash = support::fnv1a64(text_body);

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        known_urls_.insert(normalized_effective_url);
        if (!known_page_hashes_.insert(page_hash).second) {
            ++metrics_.duplicate_pages;
            return;
        }
        if (cancel_requested_) {
            return;
        }
    }

    const std::vector<std::string> links = extract_links(normalized_effective_url, *html);
    if (task.depth < settings_.max_depth) {
        std::lock_guard<std::mutex> lock(state_mutex_);
        for (const std::string& link : links) {
            if (enqueue_task_locked(link, task.depth + 1U)) {
                ++metrics_.discovered_links;
            }
        }
    }

    if (!filter_.allows_result_url(normalized_effective_url) ||
        !filter_.allows_result_content(text_body)) {
        std::lock_guard<std::mutex> lock(state_mutex_);
        ++metrics_.filtered_results;
        return;
    }

    CrawlPage page;
    page.request_url = task.url;
    page.url = normalized_effective_url;
    page.html_source = settings_.store_html_source ? *html : std::string();
    page.text_body = text_body;
    page.discovered_links = links;
    page.time_elapsed_ms = stopwatch.elapsed_ms();
    page.depth = task.depth;

    if (hooks_.should_keep_page && !hooks_.should_keep_page(page)) {
        std::lock_guard<std::mutex> lock(state_mutex_);
        ++metrics_.callback_rejections;
        return;
    }

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        if (cancel_requested_) {
            return;
        }

        results_[page.url] = page;
        ++metrics_.completed_pages;
    }

    notify_page_accepted(page);
}

//==============================================================================
// Function: WebSpider::build_top_words
// Description:
// Builds a sorted top-word table from the plain-text bodies of all accepted
// pages.
//==============================================================================
std::vector<WordStat> WebSpider::build_top_words() const {
    std::vector<WordStat> result;
    std::unordered_map<std::string, std::size_t> frequencies;

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        for (const auto& [url, page] : results_) {
            (void)url;
            for (const std::string& word : support::tokenize_words(page.text_body)) {
                if (word.size() < 3U) {
                    continue;
                }
                ++frequencies[word];
            }
        }
    }

    result.reserve(frequencies.size());
    for (const auto& [word, frequency] : frequencies) {
        result.push_back(WordStat{word, frequency});
    }

    std::sort(result.begin(), result.end(), [](const WordStat& left, const WordStat& right) {
        if (left.frequency != right.frequency) {
            return left.frequency > right.frequency;
        }
        return left.word < right.word;
    });

    if (result.size() > 50U) {
        result.resize(50U);
    }

    return result;
}

//==============================================================================
// Function: WebSpider::snapshot_metrics
// Description:
// Returns a thread-safe snapshot of the current crawl metrics.
//==============================================================================
CrawlMetrics WebSpider::snapshot_metrics() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return metrics_;
}

//==============================================================================
// Function: WebSpider::notify_task_started
// Description:
// Invokes the optional task-start hook with a fresh metrics snapshot.
//==============================================================================
void WebSpider::notify_task_started(const CrawlTask& task) const {
    if (!hooks_.on_task_started) {
        return;
    }

    try {
        hooks_.on_task_started(task, snapshot_metrics());
    } catch (...) {
    }
}

//==============================================================================
// Function: WebSpider::notify_page_accepted
// Description:
// Invokes the optional page-accepted hook with a fresh metrics snapshot.
//==============================================================================
void WebSpider::notify_page_accepted(const CrawlPage& page) const {
    if (!hooks_.on_page_accepted) {
        return;
    }

    try {
        hooks_.on_page_accepted(page, snapshot_metrics());
    } catch (...) {
    }
}

//==============================================================================
// Function: WebSpider::notify_error
// Description:
// Invokes the optional error hook with a fresh metrics snapshot.
//==============================================================================
void WebSpider::notify_error(const CrawlTask& task, std::string_view message) const {
    if (!hooks_.on_error) {
        return;
    }

    try {
        hooks_.on_error(task, message, snapshot_metrics());
    } catch (...) {
    }
}

}  // namespace webspider

