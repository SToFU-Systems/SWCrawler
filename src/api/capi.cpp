//==============================================================================
// File: api/capi.cpp
// Description:
// Implements the stable C ABI used by foreign-language integrations and shared
// library consumers.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

// Public headers
#include "webspider/capi.h"
#include "webspider/reportapi.h"
#include "webspider/versionapi.h"
#include "webspider/webspider.h"

// Project headers
#include "support/texttools.h"

struct ws_request {
    webspider::CrawlRequest request;
};

struct ws_result {
    webspider::CrawlRequest request;
    webspider::CrawlResult result;
};

namespace {

using webspider::KeywordsList;

//==============================================================================
// Function: allocate_c_string
// Description:
// Copies a UTF-8 string into a malloc-allocated buffer owned by the C caller.
//==============================================================================
char* allocate_c_string(std::string_view text) {
    char* result = static_cast<char*>(std::malloc(text.size() + 1U));
    if (result == nullptr) {
        return nullptr;
    }

    std::memcpy(result, text.data(), text.size());
    result[text.size()] = '\0';
    return result;
}

//==============================================================================
// Function: write_error_message
// Description:
// Stores an optional UTF-8 error message for the C caller.
//==============================================================================
void write_error_message(char** error_message, std::string_view message) {
    if (error_message != nullptr) {
        *error_message = allocate_c_string(message);
    }
}

//==============================================================================
// Function: get_filter_list
// Description:
// Returns one mutable request filter list selected by the C ABI enumeration.
//==============================================================================
KeywordsList* get_filter_list(webspider::CrawlRequest& request, ws_filter_list_id list_id) {
    switch (list_id) {
    case WS_FILTER_URL_RESULTS_BLACKLIST:
        return &request.filters.url_results_blacklist;
    case WS_FILTER_URL_RESULTS_WHITELIST:
        return &request.filters.url_results_whitelist;
    case WS_FILTER_URL_TASKS_BLACKLIST:
        return &request.filters.url_tasks_blacklist;
    case WS_FILTER_URL_TASKS_WHITELIST:
        return &request.filters.url_tasks_whitelist;
    case WS_FILTER_CONTENT_BLACKLIST:
        return &request.filters.content_blacklist;
    case WS_FILTER_CONTENT_WHITELIST:
        return &request.filters.content_whitelist;
    default:
        return nullptr;
    }
}

//==============================================================================
// Function: get_page
// Description:
// Returns one accepted page by zero-based index.
//==============================================================================
const webspider::CrawlPage* get_page(const ws_result* result, size_t page_index) {
    if (result == nullptr || page_index >= result->result.pages.size()) {
        return nullptr;
    }

    return &result->result.pages[page_index];
}

//==============================================================================
// Function: build_links_json
// Description:
// Serializes one page link collection as a JSON array.
//==============================================================================
std::string build_links_json(const std::vector<std::string>& links) {
    std::string output;
    output.push_back('[');
    for (std::size_t index = 0; index < links.size(); ++index) {
        if (index != 0U) {
            output += ", ";
        }

        output += "\"";
        for (const char character : links[index]) {
            if (character == '\\' || character == '"') {
                output.push_back('\\');
            }
            output.push_back(character);
        }
        output += "\"";
    }
    output.push_back(']');
    return output;
}

}  // namespace

extern "C" {

//==============================================================================
// Function: ws_version_major
// Description:
// Returns the major semantic version of the WebSpider SDK.
//==============================================================================
int ws_version_major(void) {
    return webspider::version_major();
}

//==============================================================================
// Function: ws_version_minor
// Description:
// Returns the minor semantic version of the WebSpider SDK.
//==============================================================================
int ws_version_minor(void) {
    return webspider::version_minor();
}

//==============================================================================
// Function: ws_version_patch
// Description:
// Returns the patch semantic version of the WebSpider SDK.
//==============================================================================
int ws_version_patch(void) {
    return webspider::version_patch();
}

//==============================================================================
// Function: ws_api_generation
// Description:
// Returns the public SDK generation number used for integration guidance.
//==============================================================================
int ws_api_generation(void) {
    return webspider::api_generation();
}

//==============================================================================
// Function: ws_version_string
// Description:
// Returns the zero-terminated semantic version string.
//==============================================================================
const char* ws_version_string(void) {
    return webspider::version_string();
}

//==============================================================================
// Function: ws_string_free
// Description:
// Releases a UTF-8 string buffer returned by the C ABI.
//==============================================================================
void ws_string_free(char* text) {
    std::free(text);
}

//==============================================================================
// Function: ws_request_create
// Description:
// Allocates a new crawl request handle initialized with default settings.
//==============================================================================
ws_request_t* ws_request_create(void) {
    try {
        return new ws_request();
    } catch (...) {
        return nullptr;
    }
}

//==============================================================================
// Function: ws_request_destroy
// Description:
// Releases a request handle previously created by the C ABI.
//==============================================================================
void ws_request_destroy(ws_request_t* request) {
    delete request;
}

//==============================================================================
// Function: ws_request_reset
// Description:
// Replaces the request contents with a fresh default configuration.
//==============================================================================
int ws_request_reset(ws_request_t* request) {
    if (request == nullptr) {
        return 0;
    }

    request->request = webspider::CrawlRequest();
    return 1;
}

//==============================================================================
// Function: ws_request_add_seed_url
// Description:
// Appends one seed URL to the request.
//==============================================================================
int ws_request_add_seed_url(ws_request_t* request, const char* url) {
    if (request == nullptr || url == nullptr) {
        return 0;
    }

    request->request.seed_urls.emplace_back(url);
    return 1;
}

//==============================================================================
// Function: ws_request_clear_seed_urls
// Description:
// Removes all configured seed URLs from the request.
//==============================================================================
int ws_request_clear_seed_urls(ws_request_t* request) {
    if (request == nullptr) {
        return 0;
    }

    request->request.seed_urls.clear();
    return 1;
}

//==============================================================================
// Function: ws_request_set_report_file
// Description:
// Sets the default report output path stored in the request.
//==============================================================================
int ws_request_set_report_file(ws_request_t* request, const char* report_path) {
    if (request == nullptr || report_path == nullptr) {
        return 0;
    }

    request->request.report_file = webspider::support::utf8_to_path(report_path);
    return 1;
}

//==============================================================================
// Function: ws_request_set_max_depth
// Description:
// Sets the maximum recursive crawl depth.
//==============================================================================
int ws_request_set_max_depth(ws_request_t* request, size_t max_depth) {
    if (request == nullptr) {
        return 0;
    }

    request->request.max_depth = max_depth;
    return 1;
}

//==============================================================================
// Function: ws_request_set_worker_count
// Description:
// Sets the worker thread count used inside one process.
//==============================================================================
int ws_request_set_worker_count(ws_request_t* request, size_t worker_count) {
    if (request == nullptr) {
        return 0;
    }

    request->request.worker_count = worker_count;
    return 1;
}

//==============================================================================
// Function: ws_request_set_process_count
// Description:
// Sets the worker process count used by the CLI-oriented multiprocess layer.
//==============================================================================
int ws_request_set_process_count(ws_request_t* request, size_t process_count) {
    if (request == nullptr) {
        return 0;
    }

    request->request.process_count = process_count;
    return 1;
}

//==============================================================================
// Function: ws_request_set_max_pages
// Description:
// Sets the maximum number of scheduled pages.
//==============================================================================
int ws_request_set_max_pages(ws_request_t* request, size_t max_pages) {
    if (request == nullptr) {
        return 0;
    }

    request->request.max_pages = max_pages;
    return 1;
}

//==============================================================================
// Function: ws_request_set_store_html_source
// Description:
// Enables or disables raw HTML retention for accepted pages.
//==============================================================================
int ws_request_set_store_html_source(ws_request_t* request, int enabled) {
    if (request == nullptr) {
        return 0;
    }

    request->request.store_html_source = enabled != 0;
    return 1;
}

//==============================================================================
// Function: ws_request_set_timeout_ms
// Description:
// Sets the per-request network timeout in milliseconds.
//==============================================================================
int ws_request_set_timeout_ms(ws_request_t* request, uint32_t timeout_ms) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.timeout_ms = timeout_ms;
    return 1;
}

//==============================================================================
// Function: ws_request_set_user_agent
// Description:
// Sets the outbound HTTP User-Agent string.
//==============================================================================
int ws_request_set_user_agent(ws_request_t* request, const char* user_agent) {
    if (request == nullptr || user_agent == nullptr) {
        return 0;
    }

    request->request.http.user_agent = user_agent;
    return 1;
}

//==============================================================================
// Function: ws_request_set_follow_redirects
// Description:
// Enables or disables HTTP redirect following.
//==============================================================================
int ws_request_set_follow_redirects(ws_request_t* request, int enabled) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.follow_redirects = enabled != 0;
    return 1;
}

//==============================================================================
// Function: ws_request_set_max_redirects
// Description:
// Sets the redirect hop limit.
//==============================================================================
int ws_request_set_max_redirects(ws_request_t* request, size_t max_redirects) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.max_redirects = max_redirects;
    return 1;
}

//==============================================================================
// Function: ws_request_set_verify_peer
// Description:
// Enables or disables TLS peer verification.
//==============================================================================
int ws_request_set_verify_peer(ws_request_t* request, int enabled) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.verify_peer = enabled != 0;
    return 1;
}

//==============================================================================
// Function: ws_request_set_accept_compression
// Description:
// Enables or disables compressed HTTP content negotiation.
//==============================================================================
int ws_request_set_accept_compression(ws_request_t* request, int enabled) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.accept_compression = enabled != 0;
    return 1;
}

//==============================================================================
// Function: ws_request_set_ca_bundle_path
// Description:
// Sets the explicit CA bundle path used for TLS verification.
//==============================================================================
int ws_request_set_ca_bundle_path(ws_request_t* request, const char* ca_bundle_path) {
    if (request == nullptr || ca_bundle_path == nullptr) {
        return 0;
    }

    request->request.http.ca_bundle_path = webspider::support::utf8_to_path(ca_bundle_path);
    return 1;
}

//==============================================================================
// Function: ws_request_clear_ca_bundle_path
// Description:
// Removes the explicit CA bundle override from the request.
//==============================================================================
int ws_request_clear_ca_bundle_path(ws_request_t* request) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.ca_bundle_path.reset();
    return 1;
}

//==============================================================================
// Function: ws_request_add_header
// Description:
// Appends one custom outbound HTTP header.
//==============================================================================
int ws_request_add_header(
    ws_request_t* request,
    const char* name,
    const char* value) {
    if (request == nullptr || name == nullptr || value == nullptr) {
        return 0;
    }

    request->request.http.headers.push_back(webspider::HttpHeader{name, value});
    return 1;
}

//==============================================================================
// Function: ws_request_clear_headers
// Description:
// Removes all configured custom HTTP headers from the request.
//==============================================================================
int ws_request_clear_headers(ws_request_t* request) {
    if (request == nullptr) {
        return 0;
    }

    request->request.http.headers.clear();
    return 1;
}

//==============================================================================
// Function: ws_request_set_stay_within_seed_hosts
// Description:
// Enables or disables restriction to the normalized seed hosts.
//==============================================================================
int ws_request_set_stay_within_seed_hosts(ws_request_t* request, int enabled) {
    if (request == nullptr) {
        return 0;
    }

    request->request.scope.stay_within_seed_hosts = enabled != 0;
    return 1;
}

//==============================================================================
// Function: ws_request_set_allow_subdomains
// Description:
// Enables or disables subdomain matching in host-scope rules.
//==============================================================================
int ws_request_set_allow_subdomains(ws_request_t* request, int enabled) {
    if (request == nullptr) {
        return 0;
    }

    request->request.scope.allow_subdomains = enabled != 0;
    return 1;
}

//==============================================================================
// Function: ws_request_add_allowed_host
// Description:
// Appends one host allow-list rule.
//==============================================================================
int ws_request_add_allowed_host(ws_request_t* request, const char* host) {
    if (request == nullptr || host == nullptr) {
        return 0;
    }

    request->request.scope.allowed_hosts.emplace_back(host);
    return 1;
}

//==============================================================================
// Function: ws_request_clear_allowed_hosts
// Description:
// Removes all host allow-list rules from the request.
//==============================================================================
int ws_request_clear_allowed_hosts(ws_request_t* request) {
    if (request == nullptr) {
        return 0;
    }

    request->request.scope.allowed_hosts.clear();
    return 1;
}

//==============================================================================
// Function: ws_request_add_blocked_host
// Description:
// Appends one host block-list rule.
//==============================================================================
int ws_request_add_blocked_host(ws_request_t* request, const char* host) {
    if (request == nullptr || host == nullptr) {
        return 0;
    }

    request->request.scope.blocked_hosts.emplace_back(host);
    return 1;
}

//==============================================================================
// Function: ws_request_clear_blocked_hosts
// Description:
// Removes all host block-list rules from the request.
//==============================================================================
int ws_request_clear_blocked_hosts(ws_request_t* request) {
    if (request == nullptr) {
        return 0;
    }

    request->request.scope.blocked_hosts.clear();
    return 1;
}

//==============================================================================
// Function: ws_request_add_filter_value
// Description:
// Appends one keyword to the selected filter list.
//==============================================================================
int ws_request_add_filter_value(
    ws_request_t* request,
    ws_filter_list_id list_id,
    const char* keyword) {
    if (request == nullptr || keyword == nullptr) {
        return 0;
    }

    KeywordsList* list = get_filter_list(request->request, list_id);
    if (list == nullptr) {
        return 0;
    }

    list->emplace_back(keyword);
    return 1;
}

//==============================================================================
// Function: ws_request_clear_filter_list
// Description:
// Removes all keywords from the selected filter list.
//==============================================================================
int ws_request_clear_filter_list(
    ws_request_t* request,
    ws_filter_list_id list_id) {
    if (request == nullptr) {
        return 0;
    }

    KeywordsList* list = get_filter_list(request->request, list_id);
    if (list == nullptr) {
        return 0;
    }

    list->clear();
    return 1;
}

//==============================================================================
// Function: ws_request_validate
// Description:
// Validates the configured request and optionally returns a human-readable
// error message.
//==============================================================================
int ws_request_validate(
    const ws_request_t* request,
    char** error_message) {
    if (error_message != nullptr) {
        *error_message = nullptr;
    }

    if (request == nullptr) {
        write_error_message(error_message, "The request handle is null.");
        return 0;
    }

    std::string validation_error;
    const bool valid = webspider::validate_request(request->request, &validation_error);
    if (!valid) {
        write_error_message(error_message, validation_error);
        return 0;
    }

    return 1;
}

//==============================================================================
// Function: ws_request_to_json
// Description:
// Serializes the current request configuration into UTF-8 JSON.
//==============================================================================
char* ws_request_to_json(const ws_request_t* request) {
    if (request == nullptr) {
        return nullptr;
    }

    try {
        return allocate_c_string(webspider::build_request_json(request->request));
    } catch (...) {
        return nullptr;
    }
}

//==============================================================================
// Function: ws_crawl
// Description:
// Executes a synchronous crawl from the supplied request handle.
//==============================================================================
ws_result_t* ws_crawl(
    const ws_request_t* request,
    char** error_message) {
    if (error_message != nullptr) {
        *error_message = nullptr;
    }

    if (request == nullptr) {
        write_error_message(error_message, "The request handle is null.");
        return nullptr;
    }

    try {
        auto* result_handle = new ws_result();
        result_handle->request = request->request;
        result_handle->result = webspider::crawl_now(request->request);
        return result_handle;
    } catch (const std::exception& error) {
        write_error_message(error_message, error.what());
        return nullptr;
    } catch (...) {
        write_error_message(error_message, "An unknown crawl error occurred.");
        return nullptr;
    }
}

//==============================================================================
// Function: ws_result_destroy
// Description:
// Releases a result handle previously returned by the C ABI.
//==============================================================================
void ws_result_destroy(ws_result_t* result) {
    delete result;
}

//==============================================================================
// Function: ws_result_get_page_count
// Description:
// Returns the number of accepted pages stored in the result.
//==============================================================================
size_t ws_result_get_page_count(const ws_result_t* result) {
    return result != nullptr ? result->result.pages.size() : 0U;
}

//==============================================================================
// Function: ws_result_get_elapsed_ms
// Description:
// Returns the total crawl elapsed time in milliseconds.
//==============================================================================
uint64_t ws_result_get_elapsed_ms(const ws_result_t* result) {
    return result != nullptr ? result->result.elapsed_ms : 0U;
}

//==============================================================================
// Function: ws_result_is_cancelled
// Description:
// Returns whether the crawl finished in a cancelled state.
//==============================================================================
int ws_result_is_cancelled(const ws_result_t* result) {
    return result != nullptr && result->result.cancelled ? 1 : 0;
}

//==============================================================================
// Function: ws_result_get_metrics
// Description:
// Copies the aggregate crawl metrics into a plain C structure.
//==============================================================================
int ws_result_get_metrics(
    const ws_result_t* result,
    ws_metrics_t* out_metrics) {
    if (result == nullptr || out_metrics == nullptr) {
        return 0;
    }

    out_metrics->scheduled_urls = result->result.metrics.scheduled_urls;
    out_metrics->completed_pages = result->result.metrics.completed_pages;
    out_metrics->failed_requests = result->result.metrics.failed_requests;
    out_metrics->duplicate_pages = result->result.metrics.duplicate_pages;
    out_metrics->filtered_results = result->result.metrics.filtered_results;
    out_metrics->discovered_links = result->result.metrics.discovered_links;
    out_metrics->scope_rejections = result->result.metrics.scope_rejections;
    out_metrics->callback_rejections = result->result.metrics.callback_rejections;
    return 1;
}

//==============================================================================
// Function: ws_result_get_page_url
// Description:
// Returns the normalized final URL of one accepted page.
//==============================================================================
char* ws_result_get_page_url(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    return page != nullptr ? allocate_c_string(page->url) : nullptr;
}

//==============================================================================
// Function: ws_result_get_page_request_url
// Description:
// Returns the originally requested URL of one accepted page.
//==============================================================================
char* ws_result_get_page_request_url(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    return page != nullptr ? allocate_c_string(page->request_url) : nullptr;
}

//==============================================================================
// Function: ws_result_get_page_text
// Description:
// Returns the extracted plain-text body of one accepted page.
//==============================================================================
char* ws_result_get_page_text(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    return page != nullptr ? allocate_c_string(page->text_body) : nullptr;
}

//==============================================================================
// Function: ws_result_get_page_html
// Description:
// Returns the stored HTML source of one accepted page.
//==============================================================================
char* ws_result_get_page_html(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    return page != nullptr ? allocate_c_string(page->html_source) : nullptr;
}

//==============================================================================
// Function: ws_result_get_page_depth
// Description:
// Returns the crawl depth of one accepted page.
//==============================================================================
size_t ws_result_get_page_depth(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    return page != nullptr ? page->depth : 0U;
}

//==============================================================================
// Function: ws_result_get_page_elapsed_ms
// Description:
// Returns the processing time of one accepted page in milliseconds.
//==============================================================================
uint64_t ws_result_get_page_elapsed_ms(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    return page != nullptr ? page->time_elapsed_ms : 0U;
}

//==============================================================================
// Function: ws_result_get_page_links_json
// Description:
// Returns the discovered links of one accepted page encoded as a JSON array.
//==============================================================================
char* ws_result_get_page_links_json(
    const ws_result_t* result,
    size_t page_index) {
    const webspider::CrawlPage* page = get_page(result, page_index);
    if (page == nullptr) {
        return nullptr;
    }

    try {
        return allocate_c_string(build_links_json(page->discovered_links));
    } catch (...) {
        return nullptr;
    }
}

//==============================================================================
// Function: ws_result_to_json
// Description:
// Serializes the full request plus result bundle into UTF-8 JSON.
//==============================================================================
char* ws_result_to_json(const ws_result_t* result) {
    if (result == nullptr) {
        return nullptr;
    }

    try {
        return allocate_c_string(webspider::build_json_report(result->request, result->result));
    } catch (...) {
        return nullptr;
    }
}

//==============================================================================
// Function: ws_result_write_text_report
// Description:
// Writes a human-readable text report for the completed crawl.
//==============================================================================
int ws_result_write_text_report(
    const ws_result_t* result,
    const char* report_path) {
    if (result == nullptr || report_path == nullptr) {
        return 0;
    }

    return webspider::write_text_report(
        webspider::support::utf8_to_path(report_path),
        result->request,
        result->result) ? 1 : 0;
}

//==============================================================================
// Function: ws_result_write_json_report
// Description:
// Writes a UTF-8 JSON report for the completed crawl.
//==============================================================================
int ws_result_write_json_report(
    const ws_result_t* result,
    const char* report_path) {
    if (result == nullptr || report_path == nullptr) {
        return 0;
    }

    return webspider::write_json_report(
        webspider::support::utf8_to_path(report_path),
        result->request,
        result->result) ? 1 : 0;
}

//==============================================================================
// Function: ws_result_write_csv_report
// Description:
// Writes a UTF-8 CSV page export for the completed crawl.
//==============================================================================
int ws_result_write_csv_report(
    const ws_result_t* result,
    const char* report_path) {
    if (result == nullptr || report_path == nullptr) {
        return 0;
    }

    return webspider::write_csv_report(
        webspider::support::utf8_to_path(report_path),
        result->result) ? 1 : 0;
}

}  // extern "C"
