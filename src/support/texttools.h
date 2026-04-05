//==============================================================================
// File: support/texttools.h
// Description:
// Declares text, Unicode, tokenization, and path-conversion helpers shared
// across the crawler.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace webspider::support {

//==============================================================================
// Function: utf8_to_wide
// Description:
// Converts a UTF-8 string into a wide-character string.
// Parameters:
//      text - [in] UTF-8 source text.
// Returns:
//      Wide-character representation of the input.
//==============================================================================
std::wstring utf8_to_wide(std::string_view text);

//==============================================================================
// Function: wide_to_utf8
// Description:
// Converts a wide-character string into UTF-8.
// Parameters:
//      text - [in] Wide-character source text.
// Returns:
//      UTF-8 representation of the input.
//==============================================================================
std::string wide_to_utf8(std::wstring_view text);

//==============================================================================
// Function: path_to_utf8
// Description:
// Converts a filesystem path into UTF-8 for logging and text output.
// Parameters:
//      path - [in] Filesystem path to convert.
// Returns:
//      UTF-8 representation of the path.
//==============================================================================
std::string path_to_utf8(const std::filesystem::path& path);

//==============================================================================
// Function: utf8_to_path
// Description:
// Converts a UTF-8 string into a filesystem path.
// Parameters:
//      text - [in] UTF-8 path text.
// Returns:
//      Filesystem path representation of the input.
//==============================================================================
std::filesystem::path utf8_to_path(std::string_view text);

//==============================================================================
// Function: to_lower_copy
// Description:
// Creates a lowercase wide-character copy of the provided string.
// Parameters:
//      text - [in] Wide text to normalize.
// Returns:
//      Lowercase copy of the input text.
//==============================================================================
std::wstring to_lower_copy(std::wstring_view text);

//==============================================================================
// Function: to_lower_ascii
// Description:
// Creates a lowercase ASCII copy of the provided string.
// Parameters:
//      text - [in] ASCII or UTF-8 text to normalize byte-wise.
// Returns:
//      Lowercase byte-wise copy of the input text.
//==============================================================================
std::string to_lower_ascii(std::string_view text);

//==============================================================================
// Function: trim_copy
// Description:
// Trims leading and trailing ASCII whitespace from a narrow string.
// Parameters:
//      text - [in] Text to trim.
// Returns:
//      Trimmed string copy.
//==============================================================================
std::string trim_copy(std::string_view text);

//==============================================================================
// Function: trim_copy
// Description:
// Trims leading and trailing Unicode whitespace from a wide string.
// Parameters:
//      text - [in] Wide text to trim.
// Returns:
//      Trimmed wide-string copy.
//==============================================================================
std::wstring trim_copy(std::wstring_view text);

//==============================================================================
// Function: collapse_whitespace
// Description:
// Collapses consecutive ASCII whitespace characters into single spaces.
// Parameters:
//      text - [in] Text to normalize.
// Returns:
//      Compacted text with trimmed outer whitespace.
//==============================================================================
std::string collapse_whitespace(std::string_view text);

//==============================================================================
// Function: split_list
// Description:
// Splits a list of values separated by commas or semicolons.
// Parameters:
//      text - [in] Delimited list text.
// Returns:
//      Non-empty trimmed list items.
//==============================================================================
std::vector<std::string> split_list(std::string_view text);

//==============================================================================
// Function: split_list
// Description:
// Splits a wide-character list of values separated by commas or semicolons.
// Parameters:
//      text - [in] Delimited wide-character list text.
// Returns:
//      Non-empty trimmed list items encoded as UTF-8 strings.
//==============================================================================
std::vector<std::string> split_list(std::wstring_view text);

//==============================================================================
// Function: tokenize_words
// Description:
// Tokenizes free text into lowercase words for frequency analysis.
// Parameters:
//      text - [in] UTF-8 text to tokenize.
// Returns:
//      Lowercase UTF-8 word tokens extracted from the text.
//==============================================================================
std::vector<std::string> tokenize_words(std::string_view text);

//==============================================================================
// Function: append_codepoint_as_utf8
// Description:
// Appends a Unicode code point to a UTF-8 string.
// Parameters:
//      codepoint - [in] Unicode scalar value to encode.
//      output    - [in,out] Destination UTF-8 buffer.
//==============================================================================
void append_codepoint_as_utf8(std::uint32_t codepoint, std::string& output);

}  // namespace webspider::support

