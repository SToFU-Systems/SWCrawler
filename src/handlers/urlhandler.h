//==============================================================================
// File: handlers/urlhandler.h
// Description:
// Declares the default URL-queue decision handler that can be customized to
// decide whether a discovered URL should be scheduled for deeper crawling.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "core/crawldata.h"

namespace webspider::handlers {

//==============================================================================
// Function: should_follow_url
// Description:
// Returns whether the crawler should add a discovered normalized URL to the
// pending queue and continue crawling deeper from it.
// Parameters:
//      task - [in] Candidate crawl task being evaluated.
// Returns:
//      true when the URL should be queued, otherwise false.
//==============================================================================
bool should_follow_url(const CrawlTask& task);

}  // namespace webspider::handlers
