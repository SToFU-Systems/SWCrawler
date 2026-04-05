//==============================================================================
// File: api/crawlapi.cpp
// Description:
// Implements the public library-facing crawl API on top of the internal crawl
// engine.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <mutex>
#include <stdexcept>
#include <thread>

// Public headers
#include "webspider/crawlapi.h"

// Project headers
#include "core/crawlengine.h"
#include "core/keywordfilter.h"
#include "handlers/pagehandler.h"
#include "handlers/urlhandler.h"
#include "support/texttools.h"
#include "support/urltools.h"

namespace webspider {

namespace {

//==============================================================================
// Function: normalize_host_list
// Description:
// Normalizes a host list to lowercase, trimmed, unique values.
//==============================================================================
std::vector<std::string> normalize_host_list(const std::vector<std::string>& hosts) {
    std::vector<std::string> result;
    result.reserve(hosts.size());

    // Normalize every host because scope matching should remain case-insensitive.
    for (const std::string& host : hosts) {
        std::string normalized = support::to_lower_ascii(support::trim_copy(host));
        if (!normalized.empty()) {
            result.push_back(std::move(normalized));
        }
    }

    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

//==============================================================================
// Function: normalize_seed_urls
// Description:
// Normalizes, validates, and deduplicates the seed URL list supplied by the
// caller.
//==============================================================================
std::vector<std::string> normalize_seed_urls(const CrawlRequest& request) {
    std::vector<std::string> result;
    result.reserve(request.seed_urls.size());

    // Keep only supported URLs and deduplicate them after normalization.
    for (const std::string& seed_url : request.seed_urls) {
        const std::string normalized = support::normalize_url(seed_url);
        if (!support::is_supported_url(normalized)) {
            continue;
        }

        result.push_back(normalized);
    }

    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

//==============================================================================
// Function: set_error_message
// Description:
// Writes a validation error string only when the caller supplied a destination
// buffer.
// Parameters:
//      error_message - [out,optional] Optional destination string.
//      message       - [in] Validation failure message to store.
//==============================================================================
void set_error_message(std::string* error_message, std::string_view message) {
    if (error_message != nullptr) {
        *error_message = std::string(message);
    }
}

//==============================================================================
// Function: build_filter
// Description:
// Converts the public filter configuration into the normalized internal filter
// object used by the engine.
//==============================================================================
ContentFilter build_filter(const CrawlRequest& request) {
    ContentFilter filter;
    filter.set_keywords(FilterListId::url_results_blacklist, request.filters.url_results_blacklist);
    filter.set_keywords(FilterListId::url_results_whitelist, request.filters.url_results_whitelist);
    filter.set_keywords(FilterListId::url_tasks_blacklist, request.filters.url_tasks_blacklist);
    filter.set_keywords(FilterListId::url_tasks_whitelist, request.filters.url_tasks_whitelist);
    filter.set_keywords(FilterListId::content_blacklist, request.filters.content_blacklist);
    filter.set_keywords(FilterListId::content_whitelist, request.filters.content_whitelist);
    return filter;
}

//==============================================================================
// Function: build_settings
// Description:
// Builds the normalized internal crawl settings from the public request model.
//==============================================================================
CrawlSettings build_settings(
    const CrawlRequest& request,
    const std::vector<std::string>& seed_urls) {
    CrawlSettings settings;
    settings.max_depth = request.max_depth;
    settings.worker_count = request.worker_count == 0U
        ? std::max<std::size_t>(1U, std::thread::hardware_concurrency() == 0U ? 4U : std::thread::hardware_concurrency())
        : request.worker_count;
    settings.max_pages = std::max<std::size_t>(1U, request.max_pages);
    settings.store_html_source = request.store_html_source;
    settings.http = request.http;
    settings.scope = request.scope;
    settings.scope.allowed_hosts = normalize_host_list(request.scope.allowed_hosts);
    settings.scope.blocked_hosts = normalize_host_list(request.scope.blocked_hosts);

    // Derive the normalized seed host list used by same-site crawling rules.
    for (const std::string& seed_url : seed_urls) {
        const std::string host = support::extract_url_host(seed_url);
        if (!host.empty()) {
            settings.seed_hosts.push_back(host);
        }
    }

    std::sort(settings.seed_hosts.begin(), settings.seed_hosts.end());
    settings.seed_hosts.erase(
        std::unique(settings.seed_hosts.begin(), settings.seed_hosts.end()),
        settings.seed_hosts.end());

    // Keep the HTTP defaults stable even when callers omit optional fields.
    if (settings.http.user_agent.empty()) {
        settings.http.user_agent = "WebSpider/2.0";
    }

    return settings;
}

//==============================================================================
// Function: build_hooks
// Description:
// Adapts the public callback surface to the internal engine hook interface.
//==============================================================================
CrawlHooks build_hooks(const CrawlCallbacks& callbacks) {
    CrawlHooks hooks;

    // Report task starts as public progress events.
    hooks.on_task_started = [callbacks](const CrawlTask& task, const CrawlMetrics& metrics) {
        if (!callbacks.on_task_started) {
            return;
        }

        callbacks.on_task_started(CrawlProgress{task.url, task.depth, metrics});
    };

    // Pass accepted pages directly through to the public callback surface.
    hooks.on_page_accepted = [callbacks](const CrawlPage& page, const CrawlMetrics& metrics) {
        (void)metrics;
        if (callbacks.on_page_accepted) {
            callbacks.on_page_accepted(page);
        }
    };

    // Convert engine failures into public crawl-error records.
    hooks.on_error = [callbacks](const CrawlTask& task, std::string_view message, const CrawlMetrics& metrics) {
        if (!callbacks.on_error) {
            return;
        }

        callbacks.on_error(CrawlError{task.url, task.depth, std::string(message), metrics});
    };

    // Let callers veto queueing on a per-URL basis.
    hooks.should_queue_task = [callbacks](const CrawlTask& task) {
        if (!handlers::should_follow_url(task)) {
            return false;
        }

        return !callbacks.should_queue_url || callbacks.should_queue_url(task.url, task.depth);
    };

    // Let callers veto accepting a processed page into the final result set.
    hooks.should_keep_page = [callbacks](const CrawlPage& page) {
        if (!handlers::should_keep_page(page)) {
            return false;
        }

        return !callbacks.should_keep_page || callbacks.should_keep_page(page);
    };

    return hooks;
}

//==============================================================================
// Function: convert_result
// Description:
// Converts the internal engine result map into the public result model with a
// stable page ordering.
//==============================================================================
CrawlResult convert_result(EngineResult engine_result) {
    CrawlResult result;
    result.metrics = engine_result.metrics;
    result.top_words = std::move(engine_result.top_words);
    result.elapsed_ms = engine_result.elapsed_ms;
    result.cancelled = engine_result.cancelled;

    result.pages.reserve(engine_result.pages.size());
    for (auto& [url, page] : engine_result.pages) {
        (void)url;
        result.pages.push_back(std::move(page));
    }

    std::sort(result.pages.begin(), result.pages.end(), [](const CrawlPage& left, const CrawlPage& right) {
        return left.url < right.url;
    });

    return result;
}

}  // namespace

//==============================================================================
// Class: Crawler::Impl
// Description:
// Owns the mutable state required to coordinate a running public crawler
// instance.
//==============================================================================
class Crawler::Impl {
public:
    mutable std::mutex mutex;
    CrawlCallbacks callbacks;
    WebSpider* active_engine = nullptr;
};

//==============================================================================
// Function: Crawler::Crawler
// Description:
// Creates a crawler with no registered callbacks.
//==============================================================================
Crawler::Crawler() : impl_(std::make_unique<Impl>()) {
}

//==============================================================================
// Function: Crawler::Crawler
// Description:
// Creates a crawler and stores the supplied callback set.
//==============================================================================
Crawler::Crawler(CrawlCallbacks callbacks) : impl_(std::make_unique<Impl>()) {
    impl_->callbacks = std::move(callbacks);
}

//==============================================================================
// Function: Crawler::~Crawler
// Description:
// Releases the internal crawler state associated with this library object.
//==============================================================================
Crawler::~Crawler() = default;

//==============================================================================
// Function: Crawler::Crawler
// Description:
// Moves the internal crawler state from another instance.
//==============================================================================
Crawler::Crawler(Crawler&& other) noexcept = default;

//==============================================================================
// Function: Crawler::operator=
// Description:
// Moves the internal crawler state from another instance.
//==============================================================================
Crawler& Crawler::operator=(Crawler&& other) noexcept = default;

//==============================================================================
// Function: Crawler::set_callbacks
// Description:
// Replaces the callback set used by subsequent crawl operations.
//==============================================================================
void Crawler::set_callbacks(CrawlCallbacks callbacks) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->callbacks = std::move(callbacks);
}

//==============================================================================
// Function: Crawler::callbacks
// Description:
// Returns the currently configured callback set.
//==============================================================================
CrawlCallbacks Crawler::callbacks() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->callbacks;
}

//==============================================================================
// Function: Crawler::crawl
// Description:
// Executes a crawl request and returns the final public result set.
//==============================================================================
CrawlResult Crawler::crawl(const CrawlRequest& request) {
    std::string validation_error;
    if (!validate_request(request, &validation_error)) {
        throw std::invalid_argument(validation_error);
    }

    const std::vector<std::string> seed_urls = normalize_seed_urls(request);
    CrawlCallbacks callbacks_copy;
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        if (impl_->active_engine != nullptr) {
            throw std::logic_error("The crawler is already running.");
        }

        callbacks_copy = impl_->callbacks;
    }

    ContentFilter filter = build_filter(request);
    CrawlSettings settings = build_settings(request, seed_urls);
    WebSpider engine(std::move(settings), std::move(filter), build_hooks(callbacks_copy));

    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->active_engine = &engine;
    }

    try {
        EngineResult engine_result = engine.crawl(seed_urls);

        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->active_engine = nullptr;
        return convert_result(std::move(engine_result));
    } catch (...) {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->active_engine = nullptr;
        throw;
    }
}

//==============================================================================
// Function: Crawler::crawl
// Description:
// Convenience overload that runs a crawl from a single seed URL with default
// settings.
//==============================================================================
CrawlResult Crawler::crawl(std::string_view seed_url) {
    return crawl(make_request(seed_url));
}

//==============================================================================
// Function: Crawler::cancel
// Description:
// Requests cancellation of the currently running crawl, if any.
//==============================================================================
void Crawler::cancel() {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (impl_->active_engine != nullptr) {
        impl_->active_engine->cancel();
    }
}

//==============================================================================
// Function: Crawler::is_running
// Description:
// Reports whether a crawl is currently in progress for this crawler.
//==============================================================================
bool Crawler::is_running() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->active_engine != nullptr && impl_->active_engine->is_running();
}

//==============================================================================
// Function: make_request
// Description:
// Builds a default crawl request for a single seed URL.
//==============================================================================
CrawlRequest make_request(std::string_view seed_url) {
    CrawlRequest request;
    if (!seed_url.empty()) {
        request.seed_urls.push_back(std::string(seed_url));
    }
    return request;
}

//==============================================================================
// Function: validate_request
// Description:
// Validates a crawl request before execution and returns a human-readable
// failure message when the request is not runnable.
//==============================================================================
bool validate_request(const CrawlRequest& request, std::string* error_message) {
    if (request.seed_urls.empty()) {
        set_error_message(error_message, "At least one seed URL is required.");
        return false;
    }

    if (request.max_pages == 0U) {
        set_error_message(error_message, "The max_pages value must be greater than zero.");
        return false;
    }

    if (request.process_count == 0U) {
        set_error_message(error_message, "The process_count value must be greater than zero.");
        return false;
    }

    if (request.http.timeout_ms == 0U) {
        set_error_message(error_message, "The http.timeout_ms value must be greater than zero.");
        return false;
    }

    // Validate custom headers early so request failures do not surface deep inside libcurl.
    for (const HttpHeader& header : request.http.headers) {
        if (support::trim_copy(header.name).empty()) {
            set_error_message(
                error_message,
                "Every custom HTTP header must have a non-empty name.");
            return false;
        }
    }

    if (normalize_seed_urls(request).empty()) {
        set_error_message(
            error_message,
            "At least one valid HTTP or HTTPS seed URL is required.");
        return false;
    }

    set_error_message(error_message, "");
    return true;
}

//==============================================================================
// Function: crawl_now
// Description:
// Creates a temporary crawler instance, applies the supplied callbacks, and
// executes the request immediately.
//==============================================================================
CrawlResult crawl_now(const CrawlRequest& request, CrawlCallbacks callbacks) {
    Crawler crawler(std::move(callbacks));
    return crawler.crawl(request);
}

}  // namespace webspider

