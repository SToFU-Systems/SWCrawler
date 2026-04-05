//==============================================================================
// File: include/webspider/htmltools.h
// Description:
// Public HTML helper functions for link extraction and plain-text conversion.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace webspider {

//==============================================================================
// Function: extract_links
// Description:
// Extracts absolute HTTP and HTTPS links from an HTML document by resolving
// anchor href values against the supplied base URL.
// Parameters:
//      base_url - [in] Base URL used to resolve relative links.
//      html     - [in] HTML document to scan.
// Returns:
//      A deduplicated list of discovered absolute links.
//==============================================================================
std::vector<std::string> extract_links(std::string_view base_url, std::string_view html);

//==============================================================================
// Function: html_to_text
// Description:
// Converts HTML markup into plain text suitable for keyword filtering, word
// statistics, and report previews.
// Parameters:
//      html - [in] HTML document to convert.
// Returns:
//      Plain-text representation of the document.
//==============================================================================
std::string html_to_text(std::string_view html);

}  // namespace webspider

