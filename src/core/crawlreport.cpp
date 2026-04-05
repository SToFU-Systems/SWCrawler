//==============================================================================
// File: core/crawlreport.cpp
// Description:
// Implements text, JSON, and CSV export helpers for crawl requests and crawl
// results.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <fstream>
#include <string_view>
#include <vector>

// Project headers
#include "core/crawlreport.h"
#include "support/texttools.h"
#include "webspider/versionapi.h"

namespace webspider {

namespace {

constexpr char kUtf8Bom[] = "\xEF\xBB\xBF";

//==============================================================================
// Function: write_utf8_file
// Description:
// Writes one UTF-8 text payload with BOM to the requested destination file.
//==============================================================================
bool write_utf8_file(const std::filesystem::path& file_path, std::string_view text) {
    std::ofstream output(file_path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        return false;
    }

    output.write(kUtf8Bom, sizeof(kUtf8Bom) - 1);
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    return output.good();
}

//==============================================================================
// Function: append_json_escaped
// Description:
// Appends a JSON-escaped UTF-8 string literal body to the destination buffer.
//==============================================================================
void append_json_escaped(std::string_view text, std::string& output) {
    for (const unsigned char character : text) {
        switch (character) {
        case '\"':
            output += "\\\"";
            break;
        case '\\':
            output += "\\\\";
            break;
        case '\b':
            output += "\\b";
            break;
        case '\f':
            output += "\\f";
            break;
        case '\n':
            output += "\\n";
            break;
        case '\r':
            output += "\\r";
            break;
        case '\t':
            output += "\\t";
            break;
        default:
            if (character < 0x20U) {
                static constexpr char kHex[] = "0123456789ABCDEF";
                output += "\\u00";
                output.push_back(kHex[(character >> 4U) & 0x0FU]);
                output.push_back(kHex[character & 0x0FU]);
            } else {
                output.push_back(static_cast<char>(character));
            }
            break;
        }
    }
}

//==============================================================================
// Function: append_json_string
// Description:
// Appends one fully quoted JSON string to the destination buffer.
//==============================================================================
void append_json_string(std::string_view text, std::string& output) {
    output.push_back('"');
    append_json_escaped(text, output);
    output.push_back('"');
}

//==============================================================================
// Function: append_json_string_array
// Description:
// Appends a JSON array of UTF-8 strings.
//==============================================================================
void append_json_string_array(const std::vector<std::string>& values, std::string& output) {
    output.push_back('[');
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index != 0U) {
            output += ", ";
        }

        append_json_string(values[index], output);
    }
    output.push_back(']');
}

//==============================================================================
// Function: append_request_json_body
// Description:
// Appends the body of one crawl request JSON object.
//==============================================================================
void append_request_json_body(const CrawlRequest& request, std::string& output) {
    output += "\"seed_urls\": ";
    append_json_string_array(request.seed_urls, output);
    output += ", \"report_file\": ";
    append_json_string(support::path_to_utf8(request.report_file), output);
    output += ", \"max_depth\": " + std::to_string(request.max_depth);
    output += ", \"worker_count\": " + std::to_string(request.worker_count);
    output += ", \"process_count\": " + std::to_string(request.process_count);
    output += ", \"max_pages\": " + std::to_string(request.max_pages);
    output += ", \"store_html_source\": ";
    output += request.store_html_source ? "true" : "false";

    output += ", \"http\": {";
    output += "\"timeout_ms\": " + std::to_string(request.http.timeout_ms);
    output += ", \"user_agent\": ";
    append_json_string(request.http.user_agent, output);
    output += ", \"follow_redirects\": ";
    output += request.http.follow_redirects ? "true" : "false";
    output += ", \"max_redirects\": " + std::to_string(request.http.max_redirects);
    output += ", \"verify_peer\": ";
    output += request.http.verify_peer ? "true" : "false";
    output += ", \"accept_compression\": ";
    output += request.http.accept_compression ? "true" : "false";
    output += ", \"ca_bundle_path\": ";
    if (request.http.ca_bundle_path.has_value()) {
        append_json_string(support::path_to_utf8(*request.http.ca_bundle_path), output);
    } else {
        output += "null";
    }

    output += ", \"headers\": [";
    for (std::size_t index = 0; index < request.http.headers.size(); ++index) {
        if (index != 0U) {
            output += ", ";
        }

        output += "{";
        output += "\"name\": ";
        append_json_string(request.http.headers[index].name, output);
        output += ", \"value\": ";
        append_json_string(request.http.headers[index].value, output);
        output += "}";
    }
    output += "]";
    output += "}";

    output += ", \"scope\": {";
    output += "\"stay_within_seed_hosts\": ";
    output += request.scope.stay_within_seed_hosts ? "true" : "false";
    output += ", \"allow_subdomains\": ";
    output += request.scope.allow_subdomains ? "true" : "false";
    output += ", \"allowed_hosts\": ";
    append_json_string_array(request.scope.allowed_hosts, output);
    output += ", \"blocked_hosts\": ";
    append_json_string_array(request.scope.blocked_hosts, output);
    output += "}";

    output += ", \"filters\": {";
    output += "\"url_results_blacklist\": ";
    append_json_string_array(request.filters.url_results_blacklist, output);
    output += ", \"url_results_whitelist\": ";
    append_json_string_array(request.filters.url_results_whitelist, output);
    output += ", \"url_tasks_blacklist\": ";
    append_json_string_array(request.filters.url_tasks_blacklist, output);
    output += ", \"url_tasks_whitelist\": ";
    append_json_string_array(request.filters.url_tasks_whitelist, output);
    output += ", \"content_blacklist\": ";
    append_json_string_array(request.filters.content_blacklist, output);
    output += ", \"content_whitelist\": ";
    append_json_string_array(request.filters.content_whitelist, output);
    output += "}";
}

//==============================================================================
// Function: append_metrics_json
// Description:
// Appends one crawl metrics JSON object.
//==============================================================================
void append_metrics_json(const CrawlMetrics& metrics, std::string& output) {
    output += "{";
    output += "\"scheduled_urls\": " + std::to_string(metrics.scheduled_urls);
    output += ", \"completed_pages\": " + std::to_string(metrics.completed_pages);
    output += ", \"failed_requests\": " + std::to_string(metrics.failed_requests);
    output += ", \"duplicate_pages\": " + std::to_string(metrics.duplicate_pages);
    output += ", \"filtered_results\": " + std::to_string(metrics.filtered_results);
    output += ", \"discovered_links\": " + std::to_string(metrics.discovered_links);
    output += ", \"scope_rejections\": " + std::to_string(metrics.scope_rejections);
    output += ", \"callback_rejections\": " + std::to_string(metrics.callback_rejections);
    output += "}";
}

//==============================================================================
// Function: append_result_json_body
// Description:
// Appends the body of one crawl result JSON object.
//==============================================================================
void append_result_json_body(const CrawlResult& result, std::string& output) {
    output += "\"elapsed_ms\": " + std::to_string(result.elapsed_ms);
    output += ", \"cancelled\": ";
    output += result.cancelled ? "true" : "false";
    output += ", \"metrics\": ";
    append_metrics_json(result.metrics, output);

    output += ", \"top_words\": [";
    for (std::size_t index = 0; index < result.top_words.size(); ++index) {
        if (index != 0U) {
            output += ", ";
        }

        output += "{";
        output += "\"word\": ";
        append_json_string(result.top_words[index].word, output);
        output += ", \"frequency\": " + std::to_string(result.top_words[index].frequency);
        output += "}";
    }
    output += "]";

    output += ", \"pages\": [";
    for (std::size_t index = 0; index < result.pages.size(); ++index) {
        const CrawlPage& page = result.pages[index];
        if (index != 0U) {
            output += ", ";
        }

        output += "{";
        output += "\"request_url\": ";
        append_json_string(page.request_url, output);
        output += ", \"url\": ";
        append_json_string(page.url, output);
        output += ", \"html_source\": ";
        append_json_string(page.html_source, output);
        output += ", \"text_body\": ";
        append_json_string(page.text_body, output);
        output += ", \"discovered_links\": ";
        append_json_string_array(page.discovered_links, output);
        output += ", \"time_elapsed_ms\": " + std::to_string(page.time_elapsed_ms);
        output += ", \"depth\": " + std::to_string(page.depth);
        output += "}";
    }
    output += "]";
}

//==============================================================================
// Function: csv_escape
// Description:
// Escapes one UTF-8 value for safe CSV output.
//==============================================================================
std::string csv_escape(std::string_view text) {
    std::string output;
    output.reserve(text.size() + 2U);
    output.push_back('"');
    for (const char character : text) {
        if (character == '"') {
            output += "\"\"";
        } else {
            output.push_back(character);
        }
    }
    output.push_back('"');
    return output;
}

}  // namespace

//==============================================================================
// Function: write_text_report
// Description:
// Serializes crawl settings, metrics, and accepted pages into a deterministic
// UTF-8 text report that can be inspected without additional tooling.
//==============================================================================
bool write_text_report(
    const std::filesystem::path& report_path,
    const CrawlRequest& request,
    const CrawlResult& result) {
    std::ofstream output(report_path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        return false;
    }

    // Write the report header and the high-level crawl configuration first.
    output.write(kUtf8Bom, sizeof(kUtf8Bom) - 1);
    output << "WebSpider Report\n";
    output << "================\n\n";
    output << "Version: " << version_string() << "\n";
    output << "API generation: " << api_generation() << "\n\n";
    output << "Seed URLs:\n";
    for (const std::string& seed_url : request.seed_urls) {
        output << "  - " << seed_url << '\n';
    }
    output << '\n';

    output << "Max depth: " << request.max_depth << '\n';
    output << "Worker threads: " << request.worker_count << '\n';
    output << "Worker processes: " << request.process_count << '\n';
    output << "Max scheduled pages: " << request.max_pages << '\n';
    output << "Store HTML source: " << (request.store_html_source ? "yes" : "no") << '\n';
    output << "Timeout (ms): " << request.http.timeout_ms << '\n';
    output << "User-Agent: " << request.http.user_agent << '\n';
    output << "Follow redirects: " << (request.http.follow_redirects ? "yes" : "no") << '\n';
    output << "Max redirects: " << request.http.max_redirects << '\n';
    output << "Elapsed (ms): " << result.elapsed_ms << '\n';
    output << "Cancelled: " << (result.cancelled ? "yes" : "no") << "\n\n";

    // Emit aggregate crawl counters so operators can gauge throughput and filtering.
    output << "Statistics\n";
    output << "----------\n";
    output << "Scheduled URLs: " << result.metrics.scheduled_urls << '\n';
    output << "Completed pages: " << result.metrics.completed_pages << '\n';
    output << "Failed requests: " << result.metrics.failed_requests << '\n';
    output << "Duplicate pages skipped: " << result.metrics.duplicate_pages << '\n';
    output << "Filtered results skipped: " << result.metrics.filtered_results << '\n';
    output << "Discovered links accepted: " << result.metrics.discovered_links << '\n';
    output << "Scope rejections: " << result.metrics.scope_rejections << '\n';
    output << "Callback rejections: " << result.metrics.callback_rejections << "\n\n";

    // Emit the scope section so users can see how the crawl was restricted.
    output << "Scope\n";
    output << "-----\n";
    output << "Stay within seed hosts: " << (request.scope.stay_within_seed_hosts ? "yes" : "no") << '\n';
    output << "Allow subdomains: " << (request.scope.allow_subdomains ? "yes" : "no") << '\n';
    output << "Allowed hosts:";
    if (request.scope.allowed_hosts.empty()) {
        output << " <none>";
    } else {
        for (const std::string& host : request.scope.allowed_hosts) {
            output << ' ' << host;
        }
    }
    output << '\n';
    output << "Blocked hosts:";
    if (request.scope.blocked_hosts.empty()) {
        output << " <none>";
    } else {
        for (const std::string& host : request.scope.blocked_hosts) {
            output << ' ' << host;
        }
    }
    output << "\n\n";

    // Emit the global word-frequency section before the page-by-page details.
    output << "Top Words\n";
    output << "---------\n";
    for (const WordStat& stat : result.top_words) {
        output << stat.frequency << " : " << stat.word << '\n';
    }
    output << '\n';

    // Copy pages into a sortable vector so reports remain deterministic across runs.
    std::vector<CrawlPage> pages = result.pages;
    std::sort(pages.begin(), pages.end(), [](const CrawlPage& left, const CrawlPage& right) {
        return left.url < right.url;
    });

    // Emit a compact summary for every accepted page in sorted order.
    output << "Pages\n";
    output << "-----\n";
    for (const CrawlPage& page : pages) {
        output << "URL: " << page.url << '\n';
        output << "Requested URL: " << page.request_url << '\n';
        output << "Depth: " << page.depth << '\n';
        output << "Elapsed (ms): " << page.time_elapsed_ms << '\n';
        output << "Discovered links: " << page.discovered_links.size() << '\n';
        output << "Text preview: " << page.text_body.substr(0, 240) << "\n\n";
    }

    return true;
}

//==============================================================================
// Function: write_text_report
// Description:
// Convenience overload that writes the report to the default path stored in
// the crawl request.
//==============================================================================
bool write_text_report(const CrawlRequest& request, const CrawlResult& result) {
    return write_text_report(request.report_file, request, result);
}

//==============================================================================
// Function: build_request_json
// Description:
// Serializes the crawl request configuration into a UTF-8 JSON document.
//==============================================================================
std::string build_request_json(const CrawlRequest& request) {
    std::string output;
    output.reserve(4096U);
    output += "{";
    append_request_json_body(request, output);
    output += "}";
    return output;
}

//==============================================================================
// Function: build_result_json
// Description:
// Serializes the crawl result into a UTF-8 JSON document.
//==============================================================================
std::string build_result_json(const CrawlResult& result) {
    std::string output;
    output.reserve(8192U);
    output += "{";
    append_result_json_body(result, output);
    output += "}";
    return output;
}

//==============================================================================
// Function: build_json_report
// Description:
// Serializes the request and result into one UTF-8 JSON document suitable for
// automation, bindings, and offline analysis.
//==============================================================================
std::string build_json_report(const CrawlRequest& request, const CrawlResult& result) {
    std::string output;
    output.reserve(12288U);
    output += "{";
    output += "\"library\": {";
    output += "\"name\": ";
    append_json_string("WebSpider", output);
    output += ", \"version\": ";
    append_json_string(version_string(), output);
    output += ", \"api_generation\": " + std::to_string(api_generation());
    output += "}, \"request\": {";
    append_request_json_body(request, output);
    output += "}, \"result\": {";
    append_result_json_body(result, output);
    output += "}}";
    return output;
}

//==============================================================================
// Function: write_request_json
// Description:
// Writes the crawl request configuration into a UTF-8 JSON file.
//==============================================================================
bool write_request_json(const std::filesystem::path& file_path, const CrawlRequest& request) {
    return write_utf8_file(file_path, build_request_json(request));
}

//==============================================================================
// Function: write_result_json
// Description:
// Writes the crawl result into a UTF-8 JSON file.
//==============================================================================
bool write_result_json(const std::filesystem::path& file_path, const CrawlResult& result) {
    return write_utf8_file(file_path, build_result_json(result));
}

//==============================================================================
// Function: write_json_report
// Description:
// Writes the crawl request and result into one UTF-8 JSON file.
//==============================================================================
bool write_json_report(
    const std::filesystem::path& file_path,
    const CrawlRequest& request,
    const CrawlResult& result) {
    return write_utf8_file(file_path, build_json_report(request, result));
}

//==============================================================================
// Function: write_csv_report
// Description:
// Writes the accepted crawl pages into a UTF-8 CSV file for spreadsheet and
// BI tooling.
//==============================================================================
bool write_csv_report(const std::filesystem::path& file_path, const CrawlResult& result) {
    std::ofstream output(file_path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        return false;
    }

    output.write(kUtf8Bom, sizeof(kUtf8Bom) - 1);
    output << "url,request_url,depth,elapsed_ms,discovered_links,text_body\n";

    std::vector<CrawlPage> pages = result.pages;
    std::sort(pages.begin(), pages.end(), [](const CrawlPage& left, const CrawlPage& right) {
        return left.url < right.url;
    });

    for (const CrawlPage& page : pages) {
        output << csv_escape(page.url) << ','
               << csv_escape(page.request_url) << ','
               << page.depth << ','
               << page.time_elapsed_ms << ','
               << page.discovered_links.size() << ','
               << csv_escape(page.text_body) << '\n';
    }

    return output.good();
}

}  // namespace webspider
