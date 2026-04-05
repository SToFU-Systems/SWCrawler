//==============================================================================
// File: handlers/pagehandler.cpp
// Description:
// Implements the default content decision handler used before processed pages
// are accepted into the final crawl result.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Project headers
#include "handlers/pagehandler.h"

namespace webspider::handlers {

//==============================================================================
// Function: should_keep_page
// Description:
// Default page-content handler that can be customized by project developers.
// Parameters:
//      page - [in] Processed page candidate.
// Returns:
//      true when the page should remain in the result set, otherwise false.
//==============================================================================
bool should_keep_page(const CrawlPage& page) {
    (void)page;

    // Insert project-specific page-content logic here.
    // Return true to keep the page in the final crawl result and report.
    // Return false to drop the page after it has been processed.
    // Keep the implementation free of unsafe shared mutable state, or protect
    // any shared resources explicitly when the crawler runs with many threads
    // or many worker processes.
    return true;
}

}  // namespace webspider::handlers
