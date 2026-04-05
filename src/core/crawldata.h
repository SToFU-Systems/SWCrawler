//==============================================================================
// File: core/crawldata.h
// Description:
// Declares internal data structures shared between the crawler engine, the
// filtering layer, and the public library wrapper.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace webspider {

//==============================================================================
// Type: FilterListId
// Description:
// Identifies every keyword list that can participate in URL scheduling and
// final result filtering.
//==============================================================================
enum class FilterListId : std::size_t {
    unknown = 0,
    url_results_blacklist,
    url_results_whitelist,
    url_tasks_blacklist,
    url_tasks_whitelist,
    content_blacklist,
    content_whitelist,
    count
};

//==============================================================================
// Struct: CrawlTask
// Description:
// Represents a single queued URL together with the recursion depth at which it
// should be processed.
//==============================================================================
struct CrawlTask {
    std::string url;
    std::size_t depth = 0;
};

//==============================================================================
// Struct: CrawlSettings
// Description:
// Captures the normalized runtime settings consumed directly by the internal
// crawler engine.
//==============================================================================
struct CrawlSettings {
    std::size_t max_depth = 2;
    std::size_t worker_count = 4;
    std::size_t max_pages = 256;
    bool store_html_source = true;
    HttpOptions http;
    CrawlScope scope;
    std::vector<std::string> seed_hosts;
};

//==============================================================================
// Type: PageMap
// Description:
// Internal lookup table that maps normalized URLs to their collected page
// information.
//==============================================================================
using PageMap = std::unordered_map<std::string, CrawlPage>;

//==============================================================================
// Struct: EngineResult
// Description:
// Internal crawl result format optimized for deduplication and incremental
// population before it is projected into the public API result model.
//==============================================================================
struct EngineResult {
    PageMap pages;
    CrawlMetrics metrics;
    std::vector<WordStat> top_words;
    std::uint64_t elapsed_ms = 0;
    bool cancelled = false;
};

}  // namespace webspider

