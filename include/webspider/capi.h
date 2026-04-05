//==============================================================================
// File: include/webspider/capi.h
// Description:
// Stable C ABI for consuming WebSpider from C, Python, Java, Rust, Go, and
// other FFI-capable languages through a shared library.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#if defined(WEBSPIDER_C_EXPORTS)
#define WEBSPIDER_C_API __declspec(dllexport)
#elif defined(WEBSPIDER_C_IMPORTS)
#define WEBSPIDER_C_API __declspec(dllimport)
#else
#define WEBSPIDER_C_API
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define WEBSPIDER_C_API __attribute__((visibility("default")))
#else
#define WEBSPIDER_C_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

//==============================================================================
// Type: ws_request_t
// Description:
// Opaque handle that stores a configurable WebSpider crawl request.
//==============================================================================
typedef struct ws_request ws_request_t;

//==============================================================================
// Type: ws_result_t
// Description:
// Opaque handle that stores a completed crawl together with the originating
// request configuration.
//==============================================================================
typedef struct ws_result ws_result_t;

//==============================================================================
// Enum: ws_filter_list_id
// Description:
// Identifies one request-side filter list exposed by the C ABI.
//==============================================================================
typedef enum ws_filter_list_id {
    WS_FILTER_URL_RESULTS_BLACKLIST = 1,
    WS_FILTER_URL_RESULTS_WHITELIST = 2,
    WS_FILTER_URL_TASKS_BLACKLIST = 3,
    WS_FILTER_URL_TASKS_WHITELIST = 4,
    WS_FILTER_CONTENT_BLACKLIST = 5,
    WS_FILTER_CONTENT_WHITELIST = 6
} ws_filter_list_id;

//==============================================================================
// Struct: ws_metrics_t
// Description:
// Plain C snapshot of crawl metrics that can be copied across FFI boundaries.
//==============================================================================
typedef struct ws_metrics_t {
    size_t scheduled_urls;
    size_t completed_pages;
    size_t failed_requests;
    size_t duplicate_pages;
    size_t filtered_results;
    size_t discovered_links;
    size_t scope_rejections;
    size_t callback_rejections;
} ws_metrics_t;

//==============================================================================
// Function: ws_version_major
// Description:
// Returns the major semantic version of the WebSpider SDK.
// Returns:
//      Major version number.
//==============================================================================
WEBSPIDER_C_API int ws_version_major(void);

//==============================================================================
// Function: ws_version_minor
// Description:
// Returns the minor semantic version of the WebSpider SDK.
// Returns:
//      Minor version number.
//==============================================================================
WEBSPIDER_C_API int ws_version_minor(void);

//==============================================================================
// Function: ws_version_patch
// Description:
// Returns the patch semantic version of the WebSpider SDK.
// Returns:
//      Patch version number.
//==============================================================================
WEBSPIDER_C_API int ws_version_patch(void);

//==============================================================================
// Function: ws_api_generation
// Description:
// Returns the public SDK generation number used for integration guidance.
// Returns:
//      SDK generation number.
//==============================================================================
WEBSPIDER_C_API int ws_api_generation(void);

//==============================================================================
// Function: ws_version_string
// Description:
// Returns the zero-terminated semantic version string.
// Returns:
//      Stable shared string owned by the library.
//==============================================================================
WEBSPIDER_C_API const char* ws_version_string(void);

//==============================================================================
// Function: ws_string_free
// Description:
// Releases a UTF-8 string buffer returned by the C ABI.
// Parameters:
//      text - [in] Library-allocated string buffer to free.
//==============================================================================
WEBSPIDER_C_API void ws_string_free(char* text);

//==============================================================================
// Function: ws_request_create
// Description:
// Allocates a new crawl request handle initialized with default settings.
// Returns:
//      New request handle or null on allocation failure.
//==============================================================================
WEBSPIDER_C_API ws_request_t* ws_request_create(void);

//==============================================================================
// Function: ws_request_destroy
// Description:
// Releases a request handle previously created by the C ABI.
// Parameters:
//      request - [in] Request handle to destroy.
//==============================================================================
WEBSPIDER_C_API void ws_request_destroy(ws_request_t* request);

//==============================================================================
// Function: ws_request_reset
// Description:
// Replaces the request contents with a fresh default configuration.
// Parameters:
//      request - [in,out] Request handle to reset.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_reset(ws_request_t* request);

//==============================================================================
// Function: ws_request_add_seed_url
// Description:
// Appends one seed URL to the request.
// Parameters:
//      request - [in,out] Target request handle.
//      url     - [in] UTF-8 seed URL to append.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_add_seed_url(ws_request_t* request, const char* url);

//==============================================================================
// Function: ws_request_clear_seed_urls
// Description:
// Removes all configured seed URLs from the request.
// Parameters:
//      request - [in,out] Target request handle.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_clear_seed_urls(ws_request_t* request);

//==============================================================================
// Function: ws_request_set_report_file
// Description:
// Sets the default report output path stored in the request.
// Parameters:
//      request     - [in,out] Target request handle.
//      report_path - [in] UTF-8 output path.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_report_file(ws_request_t* request, const char* report_path);

//==============================================================================
// Function: ws_request_set_max_depth
// Description:
// Sets the maximum recursive crawl depth.
// Parameters:
//      request   - [in,out] Target request handle.
//      max_depth - [in] Maximum crawl depth.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_max_depth(ws_request_t* request, size_t max_depth);

//==============================================================================
// Function: ws_request_set_worker_count
// Description:
// Sets the worker thread count used inside one process.
// Parameters:
//      request      - [in,out] Target request handle.
//      worker_count - [in] Worker thread count.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_worker_count(ws_request_t* request, size_t worker_count);

//==============================================================================
// Function: ws_request_set_process_count
// Description:
// Sets the worker process count used by the CLI-oriented multiprocess layer.
// Parameters:
//      request       - [in,out] Target request handle.
//      process_count - [in] Worker process count.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_process_count(ws_request_t* request, size_t process_count);

//==============================================================================
// Function: ws_request_set_max_pages
// Description:
// Sets the maximum number of scheduled pages.
// Parameters:
//      request   - [in,out] Target request handle.
//      max_pages - [in] Maximum number of pages to schedule.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_max_pages(ws_request_t* request, size_t max_pages);

//==============================================================================
// Function: ws_request_set_store_html_source
// Description:
// Enables or disables raw HTML retention for accepted pages.
// Parameters:
//      request - [in,out] Target request handle.
//      enabled - [in] Non-zero to keep HTML, zero to skip it.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_store_html_source(ws_request_t* request, int enabled);

//==============================================================================
// Function: ws_request_set_timeout_ms
// Description:
// Sets the per-request network timeout in milliseconds.
// Parameters:
//      request    - [in,out] Target request handle.
//      timeout_ms - [in] Timeout in milliseconds.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_timeout_ms(ws_request_t* request, uint32_t timeout_ms);

//==============================================================================
// Function: ws_request_set_user_agent
// Description:
// Sets the outbound HTTP User-Agent string.
// Parameters:
//      request    - [in,out] Target request handle.
//      user_agent - [in] UTF-8 User-Agent string.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_user_agent(ws_request_t* request, const char* user_agent);

//==============================================================================
// Function: ws_request_set_follow_redirects
// Description:
// Enables or disables HTTP redirect following.
// Parameters:
//      request - [in,out] Target request handle.
//      enabled - [in] Non-zero to follow redirects, zero to disable them.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_follow_redirects(ws_request_t* request, int enabled);

//==============================================================================
// Function: ws_request_set_max_redirects
// Description:
// Sets the redirect hop limit.
// Parameters:
//      request       - [in,out] Target request handle.
//      max_redirects - [in] Maximum redirect hops.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_max_redirects(ws_request_t* request, size_t max_redirects);

//==============================================================================
// Function: ws_request_set_verify_peer
// Description:
// Enables or disables TLS peer verification.
// Parameters:
//      request - [in,out] Target request handle.
//      enabled - [in] Non-zero to verify peers, zero to disable verification.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_verify_peer(ws_request_t* request, int enabled);

//==============================================================================
// Function: ws_request_set_accept_compression
// Description:
// Enables or disables compressed HTTP content negotiation.
// Parameters:
//      request - [in,out] Target request handle.
//      enabled - [in] Non-zero to accept compression, zero to disable it.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_accept_compression(ws_request_t* request, int enabled);

//==============================================================================
// Function: ws_request_set_ca_bundle_path
// Description:
// Sets the explicit CA bundle path used for TLS verification.
// Parameters:
//      request        - [in,out] Target request handle.
//      ca_bundle_path - [in] UTF-8 path to the CA bundle file.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_ca_bundle_path(ws_request_t* request, const char* ca_bundle_path);

//==============================================================================
// Function: ws_request_clear_ca_bundle_path
// Description:
// Removes the explicit CA bundle override from the request.
// Parameters:
//      request - [in,out] Target request handle.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_clear_ca_bundle_path(ws_request_t* request);

//==============================================================================
// Function: ws_request_add_header
// Description:
// Appends one custom outbound HTTP header.
// Parameters:
//      request - [in,out] Target request handle.
//      name    - [in] UTF-8 header name.
//      value   - [in] UTF-8 header value.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_add_header(
    ws_request_t* request,
    const char* name,
    const char* value);

//==============================================================================
// Function: ws_request_clear_headers
// Description:
// Removes all configured custom HTTP headers from the request.
// Parameters:
//      request - [in,out] Target request handle.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_clear_headers(ws_request_t* request);

//==============================================================================
// Function: ws_request_set_stay_within_seed_hosts
// Description:
// Enables or disables restriction to the normalized seed hosts.
// Parameters:
//      request - [in,out] Target request handle.
//      enabled - [in] Non-zero to restrict to seed hosts, zero to disable it.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_stay_within_seed_hosts(ws_request_t* request, int enabled);

//==============================================================================
// Function: ws_request_set_allow_subdomains
// Description:
// Enables or disables subdomain matching in host-scope rules.
// Parameters:
//      request - [in,out] Target request handle.
//      enabled - [in] Non-zero to allow subdomains, zero for exact-host rules.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_set_allow_subdomains(ws_request_t* request, int enabled);

//==============================================================================
// Function: ws_request_add_allowed_host
// Description:
// Appends one host allow-list rule.
// Parameters:
//      request - [in,out] Target request handle.
//      host    - [in] UTF-8 host rule to append.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_add_allowed_host(ws_request_t* request, const char* host);

//==============================================================================
// Function: ws_request_clear_allowed_hosts
// Description:
// Removes all host allow-list rules from the request.
// Parameters:
//      request - [in,out] Target request handle.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_clear_allowed_hosts(ws_request_t* request);

//==============================================================================
// Function: ws_request_add_blocked_host
// Description:
// Appends one host block-list rule.
// Parameters:
//      request - [in,out] Target request handle.
//      host    - [in] UTF-8 host rule to append.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_add_blocked_host(ws_request_t* request, const char* host);

//==============================================================================
// Function: ws_request_clear_blocked_hosts
// Description:
// Removes all host block-list rules from the request.
// Parameters:
//      request - [in,out] Target request handle.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_clear_blocked_hosts(ws_request_t* request);

//==============================================================================
// Function: ws_request_add_filter_value
// Description:
// Appends one keyword to the selected filter list.
// Parameters:
//      request  - [in,out] Target request handle.
//      list_id  - [in] Filter list identifier.
//      keyword  - [in] UTF-8 keyword to append.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_add_filter_value(
    ws_request_t* request,
    ws_filter_list_id list_id,
    const char* keyword);

//==============================================================================
// Function: ws_request_clear_filter_list
// Description:
// Removes all keywords from the selected filter list.
// Parameters:
//      request - [in,out] Target request handle.
//      list_id - [in] Filter list identifier.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_request_clear_filter_list(
    ws_request_t* request,
    ws_filter_list_id list_id);

//==============================================================================
// Function: ws_request_validate
// Description:
// Validates the configured request and optionally returns a human-readable
// error message.
// Parameters:
//      request       - [in] Request handle to validate.
//      error_message - [out,optional] UTF-8 error string allocated by the
//                      library when validation fails.
// Returns:
//      1 when valid, 0 when invalid or on API misuse.
//==============================================================================
WEBSPIDER_C_API int ws_request_validate(
    const ws_request_t* request,
    char** error_message);

//==============================================================================
// Function: ws_request_to_json
// Description:
// Serializes the current request configuration into UTF-8 JSON.
// Parameters:
//      request - [in] Request handle to serialize.
// Returns:
//      Library-allocated UTF-8 JSON string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_request_to_json(const ws_request_t* request);

//==============================================================================
// Function: ws_crawl
// Description:
// Executes a synchronous crawl from the supplied request handle.
// Parameters:
//      request       - [in] Request handle to execute.
//      error_message - [out,optional] UTF-8 error string allocated by the
//                      library on failure.
// Returns:
//      Completed result handle or null on failure.
//==============================================================================
WEBSPIDER_C_API ws_result_t* ws_crawl(
    const ws_request_t* request,
    char** error_message);

//==============================================================================
// Function: ws_result_destroy
// Description:
// Releases a result handle previously returned by the C ABI.
// Parameters:
//      result - [in] Result handle to destroy.
//==============================================================================
WEBSPIDER_C_API void ws_result_destroy(ws_result_t* result);

//==============================================================================
// Function: ws_result_get_page_count
// Description:
// Returns the number of accepted pages stored in the result.
// Parameters:
//      result - [in] Result handle to inspect.
// Returns:
//      Accepted page count, or zero on API misuse.
//==============================================================================
WEBSPIDER_C_API size_t ws_result_get_page_count(const ws_result_t* result);

//==============================================================================
// Function: ws_result_get_elapsed_ms
// Description:
// Returns the total crawl elapsed time in milliseconds.
// Parameters:
//      result - [in] Result handle to inspect.
// Returns:
//      Total elapsed milliseconds, or zero on API misuse.
//==============================================================================
WEBSPIDER_C_API uint64_t ws_result_get_elapsed_ms(const ws_result_t* result);

//==============================================================================
// Function: ws_result_is_cancelled
// Description:
// Returns whether the crawl finished in a cancelled state.
// Parameters:
//      result - [in] Result handle to inspect.
// Returns:
//      Non-zero when cancelled, otherwise zero.
//==============================================================================
WEBSPIDER_C_API int ws_result_is_cancelled(const ws_result_t* result);

//==============================================================================
// Function: ws_result_get_metrics
// Description:
// Copies the aggregate crawl metrics into a plain C structure.
// Parameters:
//      result      - [in] Result handle to inspect.
//      out_metrics - [out] Destination metrics structure.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_result_get_metrics(
    const ws_result_t* result,
    ws_metrics_t* out_metrics);

//==============================================================================
// Function: ws_result_get_page_url
// Description:
// Returns the normalized final URL of one accepted page.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Library-allocated UTF-8 string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_result_get_page_url(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_get_page_request_url
// Description:
// Returns the originally requested URL of one accepted page.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Library-allocated UTF-8 string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_result_get_page_request_url(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_get_page_text
// Description:
// Returns the extracted plain-text body of one accepted page.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Library-allocated UTF-8 string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_result_get_page_text(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_get_page_html
// Description:
// Returns the stored HTML source of one accepted page.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Library-allocated UTF-8 string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_result_get_page_html(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_get_page_depth
// Description:
// Returns the crawl depth of one accepted page.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Crawl depth, or zero on API misuse.
//==============================================================================
WEBSPIDER_C_API size_t ws_result_get_page_depth(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_get_page_elapsed_ms
// Description:
// Returns the processing time of one accepted page in milliseconds.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Processing time in milliseconds, or zero on API misuse.
//==============================================================================
WEBSPIDER_C_API uint64_t ws_result_get_page_elapsed_ms(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_get_page_links_json
// Description:
// Returns the discovered links of one accepted page encoded as a JSON array.
// Parameters:
//      result     - [in] Result handle to inspect.
//      page_index - [in] Zero-based accepted page index.
// Returns:
//      Library-allocated UTF-8 JSON string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_result_get_page_links_json(
    const ws_result_t* result,
    size_t page_index);

//==============================================================================
// Function: ws_result_to_json
// Description:
// Serializes the full request plus result bundle into UTF-8 JSON.
// Parameters:
//      result - [in] Result handle to serialize.
// Returns:
//      Library-allocated UTF-8 JSON string or null on failure.
//==============================================================================
WEBSPIDER_C_API char* ws_result_to_json(const ws_result_t* result);

//==============================================================================
// Function: ws_result_write_text_report
// Description:
// Writes a human-readable text report for the completed crawl.
// Parameters:
//      result      - [in] Result handle to serialize.
//      report_path - [in] UTF-8 destination file path.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_result_write_text_report(
    const ws_result_t* result,
    const char* report_path);

//==============================================================================
// Function: ws_result_write_json_report
// Description:
// Writes a UTF-8 JSON report for the completed crawl.
// Parameters:
//      result      - [in] Result handle to serialize.
//      report_path - [in] UTF-8 destination file path.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_result_write_json_report(
    const ws_result_t* result,
    const char* report_path);

//==============================================================================
// Function: ws_result_write_csv_report
// Description:
// Writes a UTF-8 CSV page export for the completed crawl.
// Parameters:
//      result      - [in] Result handle to serialize.
//      report_path - [in] UTF-8 destination file path.
// Returns:
//      1 on success, otherwise 0.
//==============================================================================
WEBSPIDER_C_API int ws_result_write_csv_report(
    const ws_result_t* result,
    const char* report_path);

#ifdef __cplusplus
}  // extern "C"
#endif
