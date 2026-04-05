//==============================================================================
// File: handlers/pagehandler.h
// Description:
// Declares the default content decision handler that can be customized to
// decide whether a processed page should remain in the final crawl result.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

namespace webspider::handlers {

//==============================================================================
// Function: should_keep_page
// Description:
// Returns whether a processed page should be accepted into the final crawl
// result set after download, parsing, and extraction.
// Parameters:
//      page - [in] Processed page candidate.
// Returns:
//      true when the page should remain in the result set, otherwise false.
//==============================================================================
bool should_keep_page(const CrawlPage& page);

}  // namespace webspider::handlers
