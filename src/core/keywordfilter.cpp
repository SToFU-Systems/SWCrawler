//==============================================================================
// File: core/keywordfilter.cpp
// Description:
// Implements keyword-list normalization and matching for the crawler filter.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>

// Project headers
#include "core/keywordfilter.h"
#include "support/texttools.h"

namespace webspider {

//==============================================================================
// Function: ContentFilter::set_keywords
// Description:
// Rebuilds the selected keyword list with normalized wide-character values so
// later matching can remain case-insensitive and Unicode-aware.
// Parameters:
//      list_id  - [in] Identifier of the filter list to replace.
//      keywords - [in] Raw keyword values provided by the caller.
//==============================================================================
void ContentFilter::set_keywords(FilterListId list_id, const KeywordsList& keywords) {
    // Ignore invalid filter identifiers so accidental misuse does not corrupt state.
    if (list_id == FilterListId::unknown || list_id >= FilterListId::count) {
        return;
    }

    // Clear the previous list first and reserve enough room for the new values.
    auto& target = keywords_[static_cast<std::size_t>(list_id)];
    target.clear();
    target.reserve(keywords.size());

    // Normalize each keyword to lowercase wide text for consistent comparisons.
    for (const std::string& keyword : keywords) {
        const std::wstring normalized_keyword =
            support::to_lower_copy(support::utf8_to_wide(keyword));
        if (!normalized_keyword.empty()) {
            target.push_back(normalized_keyword);
        }
    }
}

//==============================================================================
// Function: ContentFilter::allows_task_url
// Description:
// Applies the task URL blacklist first and then the optional whitelist to
// decide whether a discovered URL may enter the pending task queue.
// Parameters:
//      url - [in] Candidate task URL.
// Returns:
//      true when the URL may be scheduled, otherwise false.
//==============================================================================
bool ContentFilter::allows_task_url(std::string_view url) const {
    // Reject immediately when the URL matches the explicit blacklist.
    if (matches_any(FilterListId::url_tasks_blacklist, url)) {
        return false;
    }

    // Accept everything when no whitelist is configured for task URLs.
    if (!has_keywords(FilterListId::url_tasks_whitelist)) {
        return true;
    }

    // Otherwise, require at least one whitelist keyword to match.
    return matches_any(FilterListId::url_tasks_whitelist, url);
}

//==============================================================================
// Function: ContentFilter::allows_result_url
// Description:
// Applies the result URL blacklist first and then the optional whitelist to
// decide whether a processed page may appear in the final report.
// Parameters:
//      url - [in] Candidate result URL.
// Returns:
//      true when the URL may be reported, otherwise false.
//==============================================================================
bool ContentFilter::allows_result_url(std::string_view url) const {
    // Reject immediately when the result URL matches a blacklist entry.
    if (matches_any(FilterListId::url_results_blacklist, url)) {
        return false;
    }

    // Accept all result URLs when no whitelist constraint is configured.
    if (!has_keywords(FilterListId::url_results_whitelist)) {
        return true;
    }

    // Otherwise, keep only URLs that satisfy the whitelist.
    return matches_any(FilterListId::url_results_whitelist, url);
}

//==============================================================================
// Function: ContentFilter::allows_result_content
// Description:
// Applies content-level blacklist and whitelist rules to the extracted page
// text before it is persisted to the final results.
// Parameters:
//      text - [in] Extracted plain-text page content.
// Returns:
//      true when the content may be reported, otherwise false.
//==============================================================================
bool ContentFilter::allows_result_content(std::string_view text) const {
    // Drop the page when the extracted text contains blacklisted keywords.
    if (matches_any(FilterListId::content_blacklist, text)) {
        return false;
    }

    // Accept all content when no positive filter is configured.
    if (!has_keywords(FilterListId::content_whitelist)) {
        return true;
    }

    // Otherwise, require at least one content whitelist keyword to match.
    return matches_any(FilterListId::content_whitelist, text);
}

//==============================================================================
// Function: ContentFilter::has_keywords
// Description:
// Checks whether the requested filter list contains at least one normalized
// keyword entry.
// Parameters:
//      list_id - [in] Identifier of the filter list to inspect.
// Returns:
//      true when the list is populated, otherwise false.
//==============================================================================
bool ContentFilter::has_keywords(FilterListId list_id) const {
    // Treat invalid list identifiers as empty to keep callers safe.
    if (list_id == FilterListId::unknown || list_id >= FilterListId::count) {
        return false;
    }

    return !keywords_[static_cast<std::size_t>(list_id)].empty();
}

//==============================================================================
// Function: ContentFilter::matches_any
// Description:
// Converts the input text to normalized wide text and checks whether it
// contains any keyword from the selected list.
// Parameters:
//      list_id - [in] Identifier of the filter list to use.
//      text    - [in] Text to test.
// Returns:
//      true when at least one keyword is found, otherwise false.
//==============================================================================
bool ContentFilter::matches_any(FilterListId list_id, std::string_view text) const {
    // Short-circuit empty text and empty filter lists to avoid needless work.
    if (text.empty() || !has_keywords(list_id)) {
        return false;
    }

    // Normalize the inspected text exactly once before comparing against all keywords.
    const std::wstring normalized_text = support::to_lower_copy(support::utf8_to_wide(text));
    if (normalized_text.empty()) {
        return false;
    }

    // Search for any stored keyword as a substring inside the normalized text.
    const auto& list = keywords_[static_cast<std::size_t>(list_id)];
    return std::any_of(list.begin(), list.end(), [&](const std::wstring& keyword) {
        return normalized_text.find(keyword) != std::wstring::npos;
    });
}

}  // namespace webspider

