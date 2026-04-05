//==============================================================================
// File: include/webspider/crawlapi.h
// Description:
// Public high-level crawling API for using WebSpider as a reusable library.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

#include <functional>
#include <memory>
#include <string_view>

namespace webspider {

//==============================================================================
// Struct: CrawlCallbacks
// Description:
// Groups optional callbacks that allow callers to monitor and influence an
// active crawl session.
//==============================================================================
struct CrawlCallbacks {
    std::function<void(const CrawlProgress& progress)> on_task_started;
    std::function<void(const CrawlPage& page)> on_page_accepted;
    std::function<void(const CrawlError& error)> on_error;
    std::function<bool(std::string_view normalized_url, std::size_t depth)> should_queue_url;
    std::function<bool(const CrawlPage& page)> should_keep_page;
};

//==============================================================================
// Class: Crawler
// Description:
// Library entry point that executes configured crawl requests and exposes
// cancellation and progress callbacks.
//==============================================================================
class Crawler {
public:
    //==========================================================================
    // Function: Crawler
    // Description:
    // Creates a crawler with no registered callbacks.
    //==========================================================================
    Crawler();

    //==========================================================================
    // Function: Crawler
    // Description:
    // Creates a crawler and stores the supplied callback set.
    // Parameters:
    //      callbacks - [in] Callback set to use for future crawl calls.
    //==========================================================================
    explicit Crawler(CrawlCallbacks callbacks);

    //==========================================================================
    // Function: ~Crawler
    // Description:
    // Releases any internal library state associated with the crawler.
    //==========================================================================
    ~Crawler();

    //==========================================================================
    // Function: Crawler
    // Description:
    // Moves the internal crawler state from another crawler instance.
    // Parameters:
    //      other - [in,out] Source crawler whose state is being transferred.
    //==========================================================================
    Crawler(Crawler&& other) noexcept;

    //==========================================================================
    // Function: operator=
    // Description:
    // Moves the internal crawler state from another crawler instance.
    // Parameters:
    //      other - [in,out] Source crawler whose state is being transferred.
    // Returns:
    //      Reference to this crawler after the move completes.
    //==========================================================================
    Crawler& operator=(Crawler&& other) noexcept;

    //==========================================================================
    // Function: Crawler
    // Description:
    // Copy construction is disabled because crawler instances own mutable
    // runtime state and cancellation hooks.
    //==========================================================================
    Crawler(const Crawler&) = delete;

    //==========================================================================
    // Function: operator=
    // Description:
    // Copy assignment is disabled because crawler instances own mutable
    // runtime state and cancellation hooks.
    //==========================================================================
    Crawler& operator=(const Crawler&) = delete;

    //==========================================================================
    // Function: set_callbacks
    // Description:
    // Replaces the callback set used by subsequent crawl operations.
    // Parameters:
    //      callbacks - [in] New callback set to store.
    //==========================================================================
    void set_callbacks(CrawlCallbacks callbacks);

    //==========================================================================
    // Function: callbacks
    // Description:
    // Returns the currently configured callback set.
    // Returns:
    //      Copy of the stored callbacks.
    //==========================================================================
    [[nodiscard]] CrawlCallbacks callbacks() const;

    //==========================================================================
    // Function: crawl
    // Description:
    // Executes a crawl request and returns the full result set.
    // Parameters:
    //      request - [in] Crawl configuration to execute.
    // Returns:
    //      Final crawl result for the completed request.
    //==========================================================================
    [[nodiscard]] CrawlResult crawl(const CrawlRequest& request);

    //==========================================================================
    // Function: crawl
    // Description:
    // Convenience overload that runs a crawl from a single seed URL with
    // default options.
    // Parameters:
    //      seed_url - [in] Initial URL to crawl.
    // Returns:
    //      Final crawl result for the completed request.
    //==========================================================================
    [[nodiscard]] CrawlResult crawl(std::string_view seed_url);

    //==========================================================================
    // Function: cancel
    // Description:
    // Requests cancellation of the currently running crawl, if any.
    //==========================================================================
    void cancel();

    //==========================================================================
    // Function: is_running
    // Description:
    // Reports whether a crawl is currently in progress for this crawler.
    // Returns:
    //      true when a crawl is running, otherwise false.
    //==========================================================================
    [[nodiscard]] bool is_running() const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

//==============================================================================
// Function: make_request
// Description:
// Builds a default crawl request for a single seed URL.
// Parameters:
//      seed_url - [in] Initial URL to crawl.
// Returns:
//      Default-initialized request containing the supplied seed URL.
//==============================================================================
CrawlRequest make_request(std::string_view seed_url);

//==============================================================================
// Function: validate_request
// Description:
// Validates a crawl request before execution and optionally returns a human-
// readable error message that explains the first problem found.
// Parameters:
//      request       - [in] Crawl request to validate.
//      error_message - [out,optional] Destination error text on failure.
// Returns:
//      true when the request is valid enough to execute, otherwise false.
//==============================================================================
bool validate_request(const CrawlRequest& request, std::string* error_message = nullptr);

//==============================================================================
// Function: crawl_now
// Description:
// Convenience helper that creates a temporary crawler, executes the request,
// and returns the final crawl result.
// Parameters:
//      request   - [in] Crawl request to execute.
//      callbacks - [in] Optional callback set for progress and filtering.
// Returns:
//      Final crawl result for the completed request.
//==============================================================================
CrawlResult crawl_now(const CrawlRequest& request, CrawlCallbacks callbacks = {});

}  // namespace webspider

