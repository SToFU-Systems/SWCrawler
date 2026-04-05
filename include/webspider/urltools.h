//==============================================================================
// File: include/webspider/urltools.h
// Description:
// Public URL normalization, resolution, and inspection helpers used by the
// WebSpider library.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <string>
#include <string_view>

namespace webspider::support {

//==============================================================================
// Function: normalize_url
// Description:
// Normalizes a URL for task deduplication by removing fragments, normalizing
// host and scheme case, and trimming redundant trailing slashes.
// Parameters:
//      url - [in] URL to normalize.
// Returns:
//      Normalized URL or an empty string when parsing fails.
//==============================================================================
std::string normalize_url(std::string_view url);

//==============================================================================
// Function: resolve_url
// Description:
// Resolves a possibly relative URL against a normalized base URL.
// Parameters:
//      base_url - [in] Base URL used for resolution.
//      href     - [in] Relative or absolute link target.
// Returns:
//      Resolved absolute URL or an empty string on failure.
//==============================================================================
std::string resolve_url(std::string_view base_url, std::string_view href);

//==============================================================================
// Function: extract_url_host
// Description:
// Extracts the normalized host component from a URL.
// Parameters:
//      url - [in] URL to inspect.
// Returns:
//      Lowercase host name or an empty string on failure.
//==============================================================================
std::string extract_url_host(std::string_view url);

//==============================================================================
// Function: is_supported_url
// Description:
// Returns whether the supplied URL uses the HTTP or HTTPS scheme.
// Parameters:
//      url - [in] URL to inspect.
// Returns:
//      true when the URL is supported, otherwise false.
//==============================================================================
bool is_supported_url(std::string_view url);

}  // namespace webspider::support

namespace webspider {

using support::extract_url_host;
using support::is_supported_url;
using support::normalize_url;
using support::resolve_url;

}  // namespace webspider

