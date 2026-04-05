//==============================================================================
// File: include/webspider/crawlmodels.h
// Description:
// Public data models used to configure WebSpider crawl sessions and consume
// crawl results from the library.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace webspider {

//==============================================================================
// Type: KeywordsList
// Description:
// Stores raw keyword values supplied by the caller for URL and content
// filtering.
//==============================================================================
using KeywordsList = std::vector<std::string>;

//==============================================================================
// Struct: HttpHeader
// Description:
// Represents a single outbound HTTP request header.
//==============================================================================
struct HttpHeader {
    std::string name;
    std::string value;
};

//==============================================================================
// Struct: HttpOptions
// Description:
// Controls how the crawler performs HTTP and HTTPS requests.
//==============================================================================
struct HttpOptions {
    std::uint32_t timeout_ms = 10000;
    std::string user_agent = "WebSpider/2.0";
    bool follow_redirects = true;
    std::size_t max_redirects = 16;
    bool verify_peer = true;
    bool accept_compression = true;
    std::optional<std::filesystem::path> ca_bundle_path;
    std::vector<HttpHeader> headers;
};

//==============================================================================
// Struct: CrawlFilters
// Description:
// Groups every whitelist and blacklist used to control which URLs and pages
// are queued or returned.
//==============================================================================
struct CrawlFilters {
    KeywordsList url_results_blacklist;
    KeywordsList url_results_whitelist;
    KeywordsList url_tasks_blacklist;
    KeywordsList url_tasks_whitelist;
    KeywordsList content_blacklist;
    KeywordsList content_whitelist;
};

//==============================================================================
// Struct: CrawlScope
// Description:
// Restricts crawling to selected hosts and controls how subdomains are handled.
//==============================================================================
struct CrawlScope {
    bool stay_within_seed_hosts = false;
    bool allow_subdomains = true;
    std::vector<std::string> allowed_hosts;
    std::vector<std::string> blocked_hosts;
};

//==============================================================================
// Struct: CrawlRequest
// Description:
// Configures a complete crawl session, including seeds, limits, filters, HTTP
// behavior, and output preferences.
//==============================================================================
struct CrawlRequest {
    std::vector<std::string> seed_urls;
    std::filesystem::path report_file = "report.txt";
    std::size_t max_depth = 2;
    std::size_t worker_count = 0;
    std::size_t process_count = 1;
    std::size_t max_pages = 256;
    bool store_html_source = true;
    HttpOptions http;
    CrawlFilters filters;
    CrawlScope scope;
};

//==============================================================================
// Struct: CrawlPage
// Description:
// Contains the data collected for a single accepted page.
//==============================================================================
struct CrawlPage {
    std::string request_url;
    std::string url;
    std::string html_source;
    std::string text_body;
    std::vector<std::string> discovered_links;
    std::uint64_t time_elapsed_ms = 0;
    std::size_t depth = 0;
};

//==============================================================================
// Struct: WordStat
// Description:
// Represents one word-frequency pair in the aggregate crawl statistics.
//==============================================================================
struct WordStat {
    std::string word;
    std::size_t frequency = 0;
};

//==============================================================================
// Struct: CrawlMetrics
// Description:
// Accumulates counters that describe crawl throughput and rejection reasons.
//==============================================================================
struct CrawlMetrics {
    std::size_t scheduled_urls = 0;
    std::size_t completed_pages = 0;
    std::size_t failed_requests = 0;
    std::size_t duplicate_pages = 0;
    std::size_t filtered_results = 0;
    std::size_t discovered_links = 0;
    std::size_t scope_rejections = 0;
    std::size_t callback_rejections = 0;
};

//==============================================================================
// Struct: CrawlResult
// Description:
// Represents the final outcome of a crawl session as seen by library users.
//==============================================================================
struct CrawlResult {
    std::vector<CrawlPage> pages;
    CrawlMetrics metrics;
    std::vector<WordStat> top_words;
    std::uint64_t elapsed_ms = 0;
    bool cancelled = false;
};

//==============================================================================
// Struct: CrawlProgress
// Description:
// Reports point-in-time progress information during a running crawl.
//==============================================================================
struct CrawlProgress {
    std::string url;
    std::size_t depth = 0;
    CrawlMetrics metrics;
};

//==============================================================================
// Struct: CrawlError
// Description:
// Reports a fetch or processing failure for one crawl task.
//==============================================================================
struct CrawlError {
    std::string url;
    std::size_t depth = 0;
    std::string message;
    CrawlMetrics metrics;
};

}  // namespace webspider

