//==============================================================================
// File: support/urltools.cpp
// Description:
// Implements URL normalization and resolution helpers on top of the libcurl URL
// API.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <memory>
#include <optional>

// Third-party headers
#include <curl/urlapi.h>

// Project headers
#include "support/urltools.h"
#include "platform/curlruntime.h"
#include "support/texttools.h"

namespace webspider::support {

namespace {

//==============================================================================
// Struct: CurlUrlDeleter
// Description:
// Releases libcurl URL handles when they leave scope.
//==============================================================================
struct CurlUrlDeleter {
    //==========================================================================
    // Function: operator()
    // Description:
    // Frees the supplied libcurl URL handle when it is not null.
    // Parameters:
    //      handle - [in] URL handle to clean up.
    //==========================================================================
    void operator()(CURLU* handle) const noexcept {
        if (handle != nullptr) {
            curl_url_cleanup(handle);
        }
    }
};

using CurlUrlHandle = std::unique_ptr<CURLU, CurlUrlDeleter>;

//==============================================================================
// Function: create_url_handle
// Description:
// Creates a libcurl URL handle after the shared libcurl runtime has been
// initialized.
// Returns:
//      Scoped URL handle or an empty handle on failure.
//==============================================================================
CurlUrlHandle create_url_handle() {
    // Ensure the process-wide libcurl state exists before allocating URL handles.
    if (!platform::ensure_curl_global_init()) {
        return {};
    }

    return CurlUrlHandle(curl_url());
}

//==============================================================================
// Function: read_url_part
// Description:
// Reads a single URL component from a parsed libcurl URL handle.
// Parameters:
//      handle - [in] Parsed URL handle.
//      part   - [in] Requested URL component.
//      flags  - [in] Optional libcurl read flags.
// Returns:
//      Requested URL component or std::nullopt on failure.
//==============================================================================
std::optional<std::string> read_url_part(
    const CURLU* handle,
    CURLUPart part,
    unsigned int flags = 0U) {
    char* value = nullptr;
    const CURLUcode status = curl_url_get(handle, part, &value, flags);
    if (status != CURLUE_OK || value == nullptr) {
        return std::nullopt;
    }

    // Copy the result to std::string before returning ownership to libcurl.
    std::string result(value);
    curl_free(value);
    return result;
}

//==============================================================================
// Function: prepare_url_candidate
// Description:
// Produces a parse-ready URL string with trimmed whitespace and normalized
// slash direction.
// Parameters:
//      url - [in] Raw URL candidate.
// Returns:
//      Sanitized URL candidate suitable for libcurl parsing.
//==============================================================================
std::string prepare_url_candidate(std::string_view url) {
    // Trim shell and HTML whitespace before passing the URL into the parser.
    std::string candidate = trim_copy(url);

    // Replace backslashes so Windows-style paths do not confuse URL parsing.
    std::replace(candidate.begin(), candidate.end(), '\\', '/');
    return candidate;
}

//==============================================================================
// Function: normalize_url_handle
// Description:
// Applies lightweight normalization rules directly to a parsed libcurl URL
// handle and returns the final serialized URL.
// Parameters:
//      handle - [in,out] Parsed libcurl URL handle to normalize.
// Returns:
//      Normalized serialized URL.
//==============================================================================
std::string normalize_url_handle(CURLU* handle) {
    // Drop fragments because they do not affect resource identity for crawling.
    curl_url_set(handle, CURLUPART_FRAGMENT, nullptr, 0U);

    // Lowercase the scheme to keep semantically identical URLs deduplicated.
    if (const auto scheme = read_url_part(handle, CURLUPART_SCHEME)) {
        const std::string normalized_scheme = to_lower_ascii(*scheme);
        curl_url_set(handle, CURLUPART_SCHEME, normalized_scheme.c_str(), 0U);
    }

    // Lowercase the host because DNS names are case-insensitive.
    if (const auto host = read_url_part(handle, CURLUPART_HOST)) {
        const std::string normalized_host = to_lower_ascii(*host);
        curl_url_set(handle, CURLUPART_HOST, normalized_host.c_str(), 0U);
    }

    // Trim redundant trailing slashes only when no query string is present.
    const bool has_query = read_url_part(handle, CURLUPART_QUERY).has_value();
    if (!has_query) {
        if (const auto path = read_url_part(handle, CURLUPART_PATH)) {
            std::string normalized_path = *path;
            while (normalized_path.size() > 1U && normalized_path.back() == '/') {
                normalized_path.pop_back();
            }
            curl_url_set(handle, CURLUPART_PATH, normalized_path.c_str(), 0U);
        }
    }

    return read_url_part(handle, CURLUPART_URL, CURLU_NO_DEFAULT_PORT).value_or(std::string());
}

}  // namespace

//==============================================================================
// Function: normalize_url
// Description:
// Parses and normalizes a URL for deduplication and consistent storage.
// Parameters:
//      url - [in] URL to normalize.
// Returns:
//      Normalized URL or an empty string on failure.
//==============================================================================
std::string normalize_url(std::string_view url) {
    const std::string candidate = prepare_url_candidate(url);
    if (candidate.empty()) {
        return {};
    }

    // Allocate a libcurl URL handle only after confirming there is input to parse.
    const CurlUrlHandle handle = create_url_handle();
    if (!handle) {
        return {};
    }

    // Parse the URL and return the normalized serialized representation.
    if (curl_url_set(handle.get(), CURLUPART_URL, candidate.c_str(), 0U) != CURLUE_OK) {
        return {};
    }

    return normalize_url_handle(handle.get());
}

//==============================================================================
// Function: resolve_url
// Description:
// Resolves a relative or absolute link target against a normalized base URL.
// Parameters:
//      base_url - [in] Base URL used for resolution.
//      href     - [in] Relative or absolute link target.
// Returns:
//      Resolved absolute URL or an empty string on failure.
//==============================================================================
std::string resolve_url(std::string_view base_url, std::string_view href) {
    const std::string trimmed_href = trim_copy(href);
    if (trimmed_href.empty()) {
        return {};
    }

    // Skip non-navigational schemes that the crawler should never schedule.
    const std::string lowercase_href = to_lower_ascii(trimmed_href);
    if (lowercase_href.starts_with("javascript:") || lowercase_href.starts_with("mailto:") ||
        lowercase_href.starts_with("tel:")) {
        return {};
    }

    const CurlUrlHandle handle = create_url_handle();
    if (!handle) {
        return {};
    }

    // Normalize the base URL first so relative resolution starts from a canonical address.
    const std::string normalized_base = normalize_url(base_url);
    if (normalized_base.empty()) {
        return {};
    }

    if (curl_url_set(handle.get(), CURLUPART_URL, normalized_base.c_str(), 0U) != CURLUE_OK) {
        return {};
    }

    // Ask libcurl to resolve the new target on top of the already parsed base URL.
    const std::string prepared_href = prepare_url_candidate(trimmed_href);
    if (curl_url_set(handle.get(), CURLUPART_URL, prepared_href.c_str(), 0U) != CURLUE_OK) {
        return {};
    }

    return normalize_url_handle(handle.get());
}

//==============================================================================
// Function: extract_url_host
// Description:
// Extracts the normalized host component from a URL.
// Parameters:
//      url - [in] URL to inspect.
// Returns:
//      Lowercase host name or an empty string on failure.
//==============================================================================
std::string extract_url_host(std::string_view url) {
    const std::string candidate = prepare_url_candidate(url);
    if (candidate.empty()) {
        return {};
    }

    // Parse the URL and return the host name in lowercase to simplify host matching.
    const CurlUrlHandle handle = create_url_handle();
    if (!handle ||
        curl_url_set(handle.get(), CURLUPART_URL, candidate.c_str(), 0U) != CURLUE_OK) {
        return {};
    }

    const auto host = read_url_part(handle.get(), CURLUPART_HOST);
    return host ? to_lower_ascii(*host) : std::string();
}

//==============================================================================
// Function: is_supported_url
// Description:
// Checks whether a URL is syntactically valid and uses HTTP or HTTPS.
// Parameters:
//      url - [in] URL to inspect.
// Returns:
//      true when the URL is supported, otherwise false.
//==============================================================================
bool is_supported_url(std::string_view url) {
    const CurlUrlHandle handle = create_url_handle();
    if (!handle) {
        return false;
    }

    // Parse the URL first and reject empty or malformed input immediately.
    const std::string candidate = prepare_url_candidate(url);
    if (candidate.empty() ||
        curl_url_set(handle.get(), CURLUPART_URL, candidate.c_str(), 0U) != CURLUE_OK) {
        return false;
    }

    // Inspect only the scheme because the crawler supports strictly HTTP and HTTPS.
    const auto scheme = read_url_part(handle.get(), CURLUPART_SCHEME);
    if (!scheme) {
        return false;
    }

    const std::string lowercase_scheme = to_lower_ascii(*scheme);
    return lowercase_scheme == "http" || lowercase_scheme == "https";
}

}  // namespace webspider::support

