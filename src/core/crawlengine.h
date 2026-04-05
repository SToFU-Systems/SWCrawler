//==============================================================================
// File: core/crawlengine.h
// Description:
// Declares the multithreaded crawler engine responsible for scheduling URLs,
// downloading pages, filtering results, and collecting crawl metrics.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "core/crawldata.h"
#include "core/keywordfilter.h"

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <unordered_set>
#include <vector>

namespace webspider {

class HttpClient;

//==============================================================================
// Struct: CrawlHooks
// Description:
// Internal callback surface used by the public library wrapper to observe and
// influence crawl execution.
//==============================================================================
struct CrawlHooks {
    std::function<void(const CrawlTask& task, const CrawlMetrics& metrics)> on_task_started;
    std::function<void(const CrawlPage& page, const CrawlMetrics& metrics)> on_page_accepted;
    std::function<void(const CrawlTask& task, std::string_view message, const CrawlMetrics& metrics)> on_error;
    std::function<bool(const CrawlTask& task)> should_queue_task;
    std::function<bool(const CrawlPage& page)> should_keep_page;
};

//==============================================================================
// Class: WebSpider
// Description:
// Owns the crawler runtime state and coordinates a bounded worker pool that
// recursively processes URLs until the crawl is complete.
//==============================================================================
class WebSpider {
public:
    //==========================================================================
    // Function: WebSpider
    // Description:
    // Creates a crawler instance with the supplied execution settings, keyword
    // filters, and optional hook callbacks.
    // Parameters:
    //      settings - [in] Runtime settings that bound the crawl.
    //      filter   - [in] Keyword filter applied to URLs and content.
    //      hooks    - [in] Optional internal callbacks used by the public API.
    //==========================================================================
    WebSpider(CrawlSettings settings, ContentFilter filter, CrawlHooks hooks = {});

    //==========================================================================
    // Function: crawl
    // Description:
    // Starts a crawl from a single seed URL and returns the full crawl result
    // after all worker threads complete.
    // Parameters:
    //      seed_url - [in] Initial URL used to seed the crawl.
    // Returns:
    //      Final internal crawl result structure.
    //==========================================================================
    [[nodiscard]] EngineResult crawl(std::string_view seed_url);

    //==========================================================================
    // Function: crawl
    // Description:
    // Starts a crawl from multiple seed URLs and returns the full crawl result
    // after all worker threads complete.
    // Parameters:
    //      seed_urls - [in] Initial URLs used to seed the crawl.
    // Returns:
    //      Final internal crawl result structure.
    //==========================================================================
    [[nodiscard]] EngineResult crawl(const std::vector<std::string>& seed_urls);

    //==========================================================================
    // Function: cancel
    // Description:
    // Requests cancellation of the active crawl and wakes any waiting worker
    // threads.
    //==========================================================================
    void cancel();

    //==========================================================================
    // Function: is_running
    // Description:
    // Reports whether a crawl session is currently active.
    // Returns:
    //      true when a crawl is running, otherwise false.
    //==========================================================================
    [[nodiscard]] bool is_running() const;

private:
    //==========================================================================
    // Function: reset_state
    // Description:
    // Clears all state from the previous crawl so a new session starts from a
    // known empty baseline.
    //==========================================================================
    void reset_state();

    //==========================================================================
    // Function: enqueue_task_locked
    // Description:
    // Adds a new crawl task to the pending queue when it passes deduplication,
    // scope, filter, depth, callback, and page-count limits.
    // Parameters:
    //      normalized_url - [in] Normalized URL to schedule.
    //      depth          - [in] Recursion depth for the task.
    // Returns:
    //      true when the task was accepted, otherwise false.
    //==========================================================================
    bool enqueue_task_locked(const std::string& normalized_url, std::size_t depth);

    //==========================================================================
    // Function: allows_scope_url
    // Description:
    // Checks whether a normalized URL is allowed by the configured host scope.
    // Parameters:
    //      normalized_url - [in] Normalized URL to validate.
    // Returns:
    //      true when the URL is in scope, otherwise false.
    //==========================================================================
    [[nodiscard]] bool allows_scope_url(std::string_view normalized_url) const;

    //==========================================================================
    // Function: worker_loop
    // Description:
    // Runs the worker-thread loop that waits for tasks, processes them, and
    // participates in crawl completion detection.
    //==========================================================================
    void worker_loop();

    //==========================================================================
    // Function: process_task
    // Description:
    // Downloads, parses, filters, and stores the data for a single queued
    // crawl task.
    // Parameters:
    //      task   - [in] Task to process.
    //      client - [in,out] Thread-local HTTP client reused across requests.
    //==========================================================================
    void process_task(const CrawlTask& task, HttpClient& client);

    //==========================================================================
    // Function: build_top_words
    // Description:
    // Builds a sorted word-frequency table from the accepted crawl results.
    // Returns:
    //      Top word-frequency pairs derived from the stored pages.
    //==========================================================================
    [[nodiscard]] std::vector<WordStat> build_top_words() const;

    //==========================================================================
    // Function: snapshot_metrics
    // Description:
    // Returns a thread-safe snapshot of the current crawl metrics.
    // Returns:
    //      Copy of the current crawl metrics.
    //==========================================================================
    [[nodiscard]] CrawlMetrics snapshot_metrics() const;

    //==========================================================================
    // Function: notify_task_started
    // Description:
    // Invokes the optional task-start hook with a fresh metrics snapshot.
    // Parameters:
    //      task - [in] Task that has just started processing.
    //==========================================================================
    void notify_task_started(const CrawlTask& task) const;

    //==========================================================================
    // Function: notify_page_accepted
    // Description:
    // Invokes the optional page-accepted hook with a fresh metrics snapshot.
    // Parameters:
    //      page - [in] Page that has just been accepted into the results.
    //==========================================================================
    void notify_page_accepted(const CrawlPage& page) const;

    //==========================================================================
    // Function: notify_error
    // Description:
    // Invokes the optional error hook with a fresh metrics snapshot.
    // Parameters:
    //      task    - [in] Task that failed.
    //      message - [in] Error message describing the failure.
    //==========================================================================
    void notify_error(const CrawlTask& task, std::string_view message) const;

private:
    CrawlSettings settings_;
    ContentFilter filter_;
    CrawlHooks hooks_;

    mutable std::mutex state_mutex_;
    std::condition_variable queue_cv_;
    std::condition_variable completion_cv_;
    std::queue<CrawlTask> pending_tasks_;
    std::unordered_set<std::string> known_urls_;
    std::unordered_set<std::uint64_t> known_page_hashes_;
    PageMap results_;
    CrawlMetrics metrics_{};
    std::size_t active_workers_ = 0;
    bool shutdown_requested_ = false;
    bool cancel_requested_ = false;
    bool running_ = false;
};

}  // namespace webspider

