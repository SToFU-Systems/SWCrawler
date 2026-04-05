//==============================================================================
// File: platform/httpfetch.cpp
// Description:
// Implements the libcurl-backed HTTP client used by crawler workers.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <stdexcept>
#include <string>

// Third-party headers
#include <curl/curl.h>

// Project headers
#include "platform/httpfetch.h"
#include "platform/curlruntime.h"
#include "support/texttools.h"

namespace webspider {

namespace {

//==============================================================================
// Function: append_response_data
// Description:
// libcurl write callback that appends downloaded bytes to the response buffer.
// Parameters:
//      data    - [in] Raw bytes supplied by libcurl.
//      size    - [in] Size of one data element.
//      count   - [in] Number of elements.
//      context - [in,out] Pointer to the target std::string buffer.
// Returns:
//      Number of bytes consumed by the callback.
//==============================================================================
std::size_t append_response_data(char* data, std::size_t size, std::size_t count, void* context) {
    // Compute the byte count exactly as libcurl expects from the callback contract.
    const std::size_t bytes = size * count;
    auto* response = static_cast<std::string*>(context);

    // Append the freshly downloaded chunk to the response buffer in order.
    response->append(data, bytes);
    return bytes;
}

//==============================================================================
// Function: append_headers
// Description:
// Builds a libcurl header list from the configured name/value header pairs.
// Parameters:
//      headers - [in] Public header definitions to serialize.
// Returns:
//      Linked header list owned by libcurl, or nullptr when no headers exist.
//==============================================================================
curl_slist* append_headers(const std::vector<HttpHeader>& headers) {
    curl_slist* result = nullptr;

    // Serialize each header in "Name: Value" format expected by libcurl.
    for (const HttpHeader& header : headers) {
        if (header.name.empty()) {
            continue;
        }

        const std::string serialized = header.name + ": " + header.value;
        result = curl_slist_append(result, serialized.c_str());
    }

    return result;
}

}  // namespace

//==============================================================================
// Function: HttpClient::HttpClient
// Description:
// Initializes the shared libcurl runtime and creates an easy handle dedicated
// to this client instance.
// Parameters:
//      options - [in] Request and TLS options for outbound fetches.
//==============================================================================
HttpClient::HttpClient(HttpOptions options) : options_(std::move(options)) {
    // Ensure the process-wide libcurl state exists before creating a handle.
    if (!platform::ensure_curl_global_init()) {
        throw std::runtime_error("Unable to initialize libcurl.");
    }

    // Create a dedicated easy handle so each worker thread owns isolated HTTP state.
    CURL* handle = curl_easy_init();
    if (handle == nullptr) {
        throw std::runtime_error("Unable to create a libcurl easy handle.");
    }

    handle_ = handle;
}

//==============================================================================
// Function: HttpClient::~HttpClient
// Description:
// Releases the easy handle allocated for this client instance.
//==============================================================================
HttpClient::~HttpClient() {
    // Clean up only when construction completed successfully and a handle exists.
    if (handle_ != nullptr) {
        curl_easy_cleanup(static_cast<CURL*>(handle_));
    }
}

//==============================================================================
// Function: HttpClient::download
// Description:
// Performs an HTTP GET request, follows redirects when configured, enforces
// protocol and TLS constraints, and returns the response body on success.
// Parameters:
//      url           - [in] URL to request.
//      effective_url - [out,optional] Final URL after redirects.
// Returns:
//      Response body on success, or std::nullopt on failure.
//==============================================================================
std::optional<std::string> HttpClient::download(
    std::string_view url,
    std::string* effective_url) const {
    auto* handle = static_cast<CURL*>(handle_);
    if (handle == nullptr) {
        return std::nullopt;
    }

    // Resolve request-local strings before configuring the libcurl handle.
    const std::string request_url(url);
    const auto detected_ca_bundle = options_.ca_bundle_path.has_value()
        ? options_.ca_bundle_path
        : platform::detect_ca_bundle_path();
    const std::string ca_bundle_path = detected_ca_bundle
        ? support::path_to_utf8(*detected_ca_bundle)
        : std::string();

    std::string response;
    curl_slist* request_headers = append_headers(options_.headers);
    curl_easy_reset(handle);

    // Configure the request to behave as a strict crawler fetch limited to HTTP and HTTPS.
    curl_easy_setopt(handle, CURLOPT_URL, request_url.c_str());
    curl_easy_setopt(handle, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, options_.follow_redirects ? 1L : 0L);
    curl_easy_setopt(handle, CURLOPT_MAXREDIRS, static_cast<long>(options_.max_redirects));
    curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(handle, CURLOPT_ACCEPT_ENCODING, options_.accept_compression ? "" : nullptr);
    curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT_MS, static_cast<long>(options_.timeout_ms));
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, static_cast<long>(options_.timeout_ms));
#if LIBCURL_VERSION_NUM >= 0x075500
    // Prefer the non-deprecated string-based protocol configuration on modern libcurl versions.
    curl_easy_setopt(handle, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(handle, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
#else
    // Fall back to the legacy bitmask options for older libcurl releases.
    curl_easy_setopt(
        handle,
        CURLOPT_PROTOCOLS,
        static_cast<long>(CURLPROTO_HTTP | CURLPROTO_HTTPS));
    curl_easy_setopt(
        handle,
        CURLOPT_REDIR_PROTOCOLS,
        static_cast<long>(CURLPROTO_HTTP | CURLPROTO_HTTPS));
#endif
    curl_easy_setopt(handle, CURLOPT_USERAGENT, options_.user_agent.c_str());
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, &append_response_data);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(handle, CURLOPT_HTTPHEADER, request_headers);
    curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, options_.verify_peer ? 1L : 0L);
    curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, options_.verify_peer ? 2L : 0L);

#ifdef CURLSSLOPT_NATIVE_CA
    // Prefer native OS trust stores when the current libcurl build supports them.
    curl_easy_setopt(handle, CURLOPT_SSL_OPTIONS, static_cast<long>(CURLSSLOPT_NATIVE_CA));
#endif

    // Supply an explicit CA bundle only when one was configured or discovered locally.
    if (!ca_bundle_path.empty()) {
        curl_easy_setopt(handle, CURLOPT_CAINFO, ca_bundle_path.c_str());
    }

    // Perform the request and stop on any transport-level libcurl error.
    const CURLcode code = curl_easy_perform(handle);
    if (request_headers != nullptr) {
        curl_slist_free_all(request_headers);
    }

    if (code != CURLE_OK) {
        return std::nullopt;
    }

    // Accept only successful HTTP responses because crawler callers treat all others as failures.
    long response_code = 0;
    if (curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &response_code) != CURLE_OK) {
        return std::nullopt;
    }

    if (response_code < 200L || response_code >= 300L) {
        return std::nullopt;
    }

    // Return the final URL when the caller wants to keep track of redirects.
    if (effective_url != nullptr) {
        char* final_url = nullptr;
        if (curl_easy_getinfo(handle, CURLINFO_EFFECTIVE_URL, &final_url) == CURLE_OK &&
            final_url != nullptr) {
            *effective_url = final_url;
        } else {
            effective_url->clear();
        }
    }

    return response;
}

}  // namespace webspider

