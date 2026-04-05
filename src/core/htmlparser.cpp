//==============================================================================
// File: core/htmlparser.cpp
// Description:
// Implements the crawler's lightweight HTML parsing routines for extracting
// links and reducing markup to filterable plain text without browser runtime
// dependencies.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <cctype>
#include <cstdlib>
#include <string>
#include <unordered_set>

// Project headers
#include "core/htmlparser.h"
#include "support/texttools.h"
#include "support/urltools.h"

namespace webspider {

namespace {

//==============================================================================
// Function: decode_entity
// Description:
// Decodes a supported HTML entity and appends the decoded character or
// characters to the output buffer.
// Parameters:
//      entity - [in] Raw entity text including '&' and ';'.
//      output - [in,out] Destination plain-text buffer.
// Returns:
//      true when the entity was recognized and decoded, otherwise false.
//==============================================================================
bool decode_entity(std::string_view entity, std::string& output) {
    // Normalize the entity because HTML entity names are case-insensitive.
    const std::string lowercase = support::to_lower_ascii(entity);
    if (lowercase == "&amp;") {
        output.push_back('&');
        return true;
    }
    if (lowercase == "&lt;") {
        output.push_back('<');
        return true;
    }
    if (lowercase == "&gt;") {
        output.push_back('>');
        return true;
    }
    if (lowercase == "&quot;") {
        output.push_back('"');
        return true;
    }
    if (lowercase == "&apos;" || lowercase == "&#39;") {
        output.push_back('\'');
        return true;
    }
    if (lowercase == "&nbsp;") {
        output.push_back(' ');
        return true;
    }

    // Support numeric entities so non-ASCII text survives HTML-to-text conversion.
    if (lowercase.size() > 3U && lowercase.starts_with("&#") && lowercase.ends_with(';')) {
        const bool hex = lowercase[2] == 'x';
        const char* begin = lowercase.data() + (hex ? 3 : 2);
        const std::size_t length = lowercase.size() - (hex ? 4U : 3U);

        char* end = nullptr;
        const std::uint32_t codepoint = static_cast<std::uint32_t>(
            std::strtoul(std::string(begin, length).c_str(), &end, hex ? 16 : 10));
        if (end != nullptr && *end == '\0') {
            support::append_codepoint_as_utf8(codepoint, output);
            return true;
        }
    }

    return false;
}

//==============================================================================
// Function: read_attribute_value
// Description:
// Reads an HTML attribute value that starts at the provided offset, supporting
// both quoted and unquoted attribute syntax.
// Parameters:
//      html  - [in] HTML source text.
//      start - [in] First position after the '=' sign.
//      end   - [in] End position of the current tag.
// Returns:
//      Extracted attribute value or an empty string on failure.
//==============================================================================
std::string read_attribute_value(std::string_view html, std::size_t start, std::size_t end) {
    // Skip optional whitespace so both compact and spaced attributes are supported.
    std::size_t value_begin = start;
    while (value_begin < end &&
           std::isspace(static_cast<unsigned char>(html[value_begin])) != 0) {
        ++value_begin;
    }

    if (value_begin >= end) {
        return {};
    }

    // Handle quoted attribute values because they are the most common HTML form.
    if (html[value_begin] == '"' || html[value_begin] == '\'') {
        const char quote = html[value_begin];
        const std::size_t value_end = html.find(quote, value_begin + 1U);
        if (value_end == std::string_view::npos || value_end > end) {
            return {};
        }
        return std::string(html.substr(value_begin + 1U, value_end - value_begin - 1U));
    }

    // Fall back to reading an unquoted value until whitespace or tag end.
    std::size_t value_end = value_begin;
    while (value_end < end &&
           std::isspace(static_cast<unsigned char>(html[value_end])) == 0 &&
           html[value_end] != '>') {
        ++value_end;
    }

    return std::string(html.substr(value_begin, value_end - value_begin));
}

}  // namespace

//==============================================================================
// Function: extract_links
// Description:
// Scans anchor tags, resolves each href against the base URL, and returns a
// deduplicated list of supported absolute links.
// Parameters:
//      base_url - [in] Base URL used to resolve relative href values.
//      html     - [in] HTML source document to scan.
// Returns:
//      Unique resolved HTTP and HTTPS links discovered in the document.
//==============================================================================
std::vector<std::string> extract_links(std::string_view base_url, std::string_view html) {
    std::vector<std::string> result;
    std::unordered_set<std::string> unique_links;

    // Keep a lowercase shadow copy so tag and attribute lookup is case-insensitive.
    const std::string lowercase_html = support::to_lower_ascii(html);

    // Walk every anchor tag sequentially and inspect only its own tag boundary.
    std::size_t position = 0;
    while ((position = lowercase_html.find("<a", position)) != std::string::npos) {
        const std::size_t tag_end = lowercase_html.find('>', position + 2U);
        if (tag_end == std::string::npos) {
            break;
        }

        // Require an href attribute inside the current anchor tag before resolving anything.
        const std::size_t href_pos = lowercase_html.find("href", position + 2U);
        if (href_pos == std::string::npos || href_pos > tag_end) {
            position = tag_end + 1U;
            continue;
        }

        const std::size_t equals_pos = lowercase_html.find('=', href_pos + 4U);
        if (equals_pos == std::string::npos || equals_pos > tag_end) {
            position = tag_end + 1U;
            continue;
        }

        // Resolve the href and keep it only when it is a supported unique URL.
        const std::string href = read_attribute_value(html, equals_pos + 1U, tag_end);
        const std::string resolved = support::resolve_url(base_url, href);
        if (!resolved.empty() && support::is_supported_url(resolved) &&
            unique_links.emplace(resolved).second) {
            result.push_back(resolved);
        }

        position = tag_end + 1U;
    }

    return result;
}

//==============================================================================
// Function: html_to_text
// Description:
// Converts raw HTML to plain text by stripping tags, skipping non-content
// sections, decoding known entities, and normalizing whitespace.
// Parameters:
//      html - [in] HTML source to convert.
// Returns:
//      Collapsed plain-text representation of the document.
//==============================================================================
std::string html_to_text(std::string_view html) {
    std::string text;
    text.reserve(html.size());
    const std::string lowercase_html = support::to_lower_ascii(html);

    // Scan the document character by character to preserve text ordering.
    std::size_t index = 0;
    while (index < html.size()) {
        if (html[index] == '<') {
            // Skip script blocks entirely because their content is not meaningful page text.
            if (lowercase_html.compare(index, 7U, "<script") == 0) {
                const std::size_t close = lowercase_html.find("</script", index + 7U);
                if (close == std::string::npos) {
                    break;
                }
                const std::size_t close_end = lowercase_html.find('>', close);
                index = (close_end == std::string::npos) ? html.size() : (close_end + 1U);
                text.push_back(' ');
                continue;
            }

            // Skip style blocks for the same reason because CSS is noise for text analysis.
            if (lowercase_html.compare(index, 6U, "<style") == 0) {
                const std::size_t close = lowercase_html.find("</style", index + 6U);
                if (close == std::string::npos) {
                    break;
                }
                const std::size_t close_end = lowercase_html.find('>', close);
                index = (close_end == std::string::npos) ? html.size() : (close_end + 1U);
                text.push_back(' ');
                continue;
            }

            // Replace ordinary tags with a separator so adjacent words do not merge.
            const std::size_t tag_end = html.find('>', index + 1U);
            if (tag_end == std::string::npos) {
                break;
            }

            text.push_back(' ');
            index = tag_end + 1U;
            continue;
        }

        if (html[index] == '&') {
            // Decode short entities inline so the resulting text remains human-readable.
            const std::size_t entity_end = html.find(';', index + 1U);
            if (entity_end != std::string::npos && (entity_end - index) <= 12U) {
                const std::string_view entity = html.substr(index, entity_end - index + 1U);
                if (decode_entity(entity, text)) {
                    index = entity_end + 1U;
                    continue;
                }
            }
        }

        // Preserve ordinary characters exactly as they appear in the document.
        text.push_back(html[index]);
        ++index;
    }

    // Collapse whitespace at the end so downstream filters and reports stay compact.
    return support::collapse_whitespace(text);
}

}  // namespace webspider

