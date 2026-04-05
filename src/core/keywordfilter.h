//==============================================================================
// File: core/keywordfilter.h
// Description:
// Declares the keyword-based filtering component used to accept or reject URLs
// and page content during crawling.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "core/crawldata.h"

#include <array>
#include <string_view>
#include <vector>

namespace webspider {

//==============================================================================
// Class: ContentFilter
// Description:
// Stores normalized keyword lists and evaluates whitelist and blacklist
// decisions for queued URLs, reported URLs, and extracted page text.
//==============================================================================
class ContentFilter {
public:
    //==========================================================================
    // Function: set_keywords
    // Description:
    // Replaces the keyword list associated with the requested filter slot after
    // normalizing values for case-insensitive matching.
    // Parameters:
    //      list_id  - [in] Identifier of the list to replace.
    //      keywords - [in] Raw keyword values supplied by the caller.
    //==========================================================================
    void set_keywords(FilterListId list_id, const KeywordsList& keywords);

    //==========================================================================
    // Function: allows_task_url
    // Description:
    // Returns whether the supplied URL is allowed to enter the pending task
    // queue according to the configured task whitelist and blacklist.
    // Parameters:
    //      url - [in] Candidate URL to evaluate.
    // Returns:
    //      true when the URL may be scheduled, otherwise false.
    //==========================================================================
    [[nodiscard]] bool allows_task_url(std::string_view url) const;

    //==========================================================================
    // Function: allows_result_url
    // Description:
    // Returns whether the supplied URL is allowed to appear in the final crawl
    // results according to the configured result filters.
    // Parameters:
    //      url - [in] Candidate result URL to evaluate.
    // Returns:
    //      true when the URL may be reported, otherwise false.
    //==========================================================================
    [[nodiscard]] bool allows_result_url(std::string_view url) const;

    //==========================================================================
    // Function: allows_result_content
    // Description:
    // Returns whether the extracted page text is allowed to appear in the
    // final results according to the configured content filters.
    // Parameters:
    //      text - [in] Plain-text page content to evaluate.
    // Returns:
    //      true when the content may be reported, otherwise false.
    //==========================================================================
    [[nodiscard]] bool allows_result_content(std::string_view text) const;

private:
    //==========================================================================
    // Function: has_keywords
    // Description:
    // Checks whether the requested filter list contains at least one keyword.
    // Parameters:
    //      list_id - [in] Filter list identifier to inspect.
    // Returns:
    //      true when the list is populated, otherwise false.
    //==========================================================================
    [[nodiscard]] bool has_keywords(FilterListId list_id) const;

    //==========================================================================
    // Function: matches_any
    // Description:
    // Performs case-insensitive matching of the supplied text against the
    // requested keyword list.
    // Parameters:
    //      list_id - [in] Filter list identifier to use.
    //      text    - [in] Text to test against the stored keywords.
    // Returns:
    //      true when at least one keyword matches, otherwise false.
    //==========================================================================
    [[nodiscard]] bool matches_any(FilterListId list_id, std::string_view text) const;

private:
    std::array<std::vector<std::wstring>, static_cast<std::size_t>(FilterListId::count)> keywords_{};
};

}  // namespace webspider

