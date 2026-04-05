//==============================================================================
// File: handlers/urlhandler.cpp
// Description:
// Implements the default URL-queue decision handler used before discovered
// URLs are added to the crawl queue.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Project headers
#include "handlers/urlhandler.h"

namespace webspider::handlers {

//==============================================================================
// Function: should_follow_url
// Description:
// Default URL handler that can be customized by project developers.
// Parameters:
//      task - [in] Candidate crawl task being evaluated.
// Returns:
//      true when the URL should be queued, otherwise false.
//==============================================================================
bool should_follow_url(const CrawlTask& task) {
    (void)task;

    // Insert project-specific URL routing logic here.
    // Return true to add the discovered normalized URL to the pending queue and
    // continue crawling deeper from it.
    // Return false to skip queueing this URL.
    // Keep the implementation free of unsafe shared mutable state, or protect
    // any shared resources explicitly when the crawler runs with many threads
    // or many worker processes.
    return true;
}

}  // namespace webspider::handlers
