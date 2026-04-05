//==============================================================================
// File: support/texttools.cpp
// Description:
// Implements UTF-8 conversion, case normalization, trimming, tokenization, and
// path-conversion helpers shared across the crawler.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <cctype>
#include <cwctype>

// Project headers
#include "support/texttools.h"

namespace webspider::support {

namespace {

//==============================================================================
// Constant: kReplacementCodepoint
// Description:
// Replacement character used when malformed UTF-8 data is encountered.
//==============================================================================
constexpr std::uint32_t kReplacementCodepoint = 0xFFFD;

//==============================================================================
// Function: decode_utf8_codepoint
// Description:
// Decodes a single UTF-8 code point and advances the supplied index.
// Parameters:
//      text  - [in] UTF-8 source text.
//      index - [in,out] Current byte position, advanced past the decoded unit.
// Returns:
//      Decoded Unicode code point, or the replacement character on failure.
//==============================================================================
std::uint32_t decode_utf8_codepoint(std::string_view text, std::size_t& index) {
    // Guard against out-of-range reads when callers reach the end of the string.
    if (index >= text.size()) {
        return kReplacementCodepoint;
    }

    // Read the leading byte and detect the sequence width.
    const unsigned char lead = static_cast<unsigned char>(text[index++]);
    if ((lead & 0x80U) == 0U) {
        return lead;
    }

    std::uint32_t codepoint = 0;
    std::size_t continuation_count = 0;
    std::uint32_t minimum_value = 0;

    // Classify the UTF-8 sequence so later validation can reject overlong encodings.
    if ((lead & 0xE0U) == 0xC0U) {
        codepoint = lead & 0x1FU;
        continuation_count = 1;
        minimum_value = 0x80U;
    } else if ((lead & 0xF0U) == 0xE0U) {
        codepoint = lead & 0x0FU;
        continuation_count = 2;
        minimum_value = 0x800U;
    } else if ((lead & 0xF8U) == 0xF0U) {
        codepoint = lead & 0x07U;
        continuation_count = 3;
        minimum_value = 0x10000U;
    } else {
        return kReplacementCodepoint;
    }

    // Reject truncated sequences before consuming continuation bytes.
    if ((index + continuation_count) > text.size()) {
        index = text.size();
        return kReplacementCodepoint;
    }

    // Fold every continuation byte into the resulting Unicode scalar value.
    for (std::size_t offset = 0; offset < continuation_count; ++offset) {
        const unsigned char continuation = static_cast<unsigned char>(text[index++]);
        if ((continuation & 0xC0U) != 0x80U) {
            return kReplacementCodepoint;
        }

        codepoint = (codepoint << 6U) | static_cast<std::uint32_t>(continuation & 0x3FU);
    }

    // Reject overlong sequences, invalid Unicode ranges, and surrogate values.
    if (codepoint < minimum_value || codepoint > 0x10FFFFU ||
        (codepoint >= 0xD800U && codepoint <= 0xDFFFU)) {
        return kReplacementCodepoint;
    }

    return codepoint;
}

//==============================================================================
// Function: append_codepoint_as_wide
// Description:
// Appends a Unicode code point to a wide-character string, using surrogate
// pairs when wchar_t is 16 bits wide.
// Parameters:
//      codepoint - [in] Unicode scalar value to append.
//      output    - [in,out] Destination wide-character buffer.
//==============================================================================
void append_codepoint_as_wide(std::uint32_t codepoint, std::wstring& output) {
    // Write the code point directly when wchar_t already stores full Unicode scalars.
    if constexpr (sizeof(wchar_t) >= 4U) {
        output.push_back(static_cast<wchar_t>(codepoint));
        return;
    }

    // Emit BMP values directly on UTF-16 platforms.
    if (codepoint <= 0xFFFFU) {
        output.push_back(static_cast<wchar_t>(codepoint));
        return;
    }

    // Encode supplementary-plane code points as a UTF-16 surrogate pair.
    const std::uint32_t adjusted = codepoint - 0x10000U;
    output.push_back(static_cast<wchar_t>(0xD800U + (adjusted >> 10U)));
    output.push_back(static_cast<wchar_t>(0xDC00U + (adjusted & 0x3FFU)));
}

}  // namespace

//==============================================================================
// Function: utf8_to_wide
// Description:
// Converts UTF-8 text into a wide-character string while replacing malformed
// byte sequences.
// Parameters:
//      text - [in] UTF-8 source text.
// Returns:
//      Wide-character representation of the input.
//==============================================================================
std::wstring utf8_to_wide(std::string_view text) {
    std::wstring result;
    result.reserve(text.size());

    // Decode the UTF-8 input sequentially so invalid bytes do not abort conversion.
    std::size_t index = 0;
    while (index < text.size()) {
        append_codepoint_as_wide(decode_utf8_codepoint(text, index), result);
    }

    return result;
}

//==============================================================================
// Function: wide_to_utf8
// Description:
// Converts wide-character text to UTF-8 while handling UTF-16 surrogate pairs
// on platforms where wchar_t is 16 bits wide.
// Parameters:
//      text - [in] Wide-character source text.
// Returns:
//      UTF-8 representation of the input.
//==============================================================================
std::string wide_to_utf8(std::wstring_view text) {
    std::string result;
    result.reserve(text.size());

    // Encode one Unicode scalar value at a time to preserve malformed data handling.
    for (std::size_t index = 0; index < text.size(); ++index) {
        std::uint32_t codepoint = static_cast<std::uint32_t>(text[index]);

        if constexpr (sizeof(wchar_t) == 2U) {
            // Merge valid UTF-16 surrogate pairs into a single Unicode scalar value.
            if (codepoint >= 0xD800U && codepoint <= 0xDBFFU) {
                if ((index + 1U) < text.size()) {
                    const std::uint32_t low = static_cast<std::uint32_t>(text[index + 1U]);
                    if (low >= 0xDC00U && low <= 0xDFFFU) {
                        codepoint =
                            0x10000U + (((codepoint - 0xD800U) << 10U) | (low - 0xDC00U));
                        ++index;
                    } else {
                        codepoint = kReplacementCodepoint;
                    }
                } else {
                    codepoint = kReplacementCodepoint;
                }
            } else if (codepoint >= 0xDC00U && codepoint <= 0xDFFFU) {
                codepoint = kReplacementCodepoint;
            }
        }

        append_codepoint_as_utf8(codepoint, result);
    }

    return result;
}

//==============================================================================
// Function: path_to_utf8
// Description:
// Converts a filesystem path object into a UTF-8 string suitable for logging
// and text output.
// Parameters:
//      path - [in] Filesystem path to convert.
// Returns:
//      UTF-8 representation of the path.
//==============================================================================
std::string path_to_utf8(const std::filesystem::path& path) {
    // Use the portable u8string view to preserve Unicode file names exactly.
    const auto path_u8 = path.u8string();
    return std::string(path_u8.begin(), path_u8.end());
}

//==============================================================================
// Function: utf8_to_path
// Description:
// Converts UTF-8 text into a filesystem path without relying on locale-specific
// narrow encodings.
// Parameters:
//      text - [in] UTF-8 path text.
// Returns:
//      Filesystem path representation of the input.
//==============================================================================
std::filesystem::path utf8_to_path(std::string_view text) {
    std::u8string path_u8;
    path_u8.reserve(text.size());

    // Copy bytes one by one into a char8_t buffer because std::filesystem expects UTF-8 code units.
    for (const unsigned char value : text) {
        path_u8.push_back(static_cast<char8_t>(value));
    }

    return std::filesystem::path(path_u8);
}

//==============================================================================
// Function: to_lower_copy
// Description:
// Produces a lowercase copy of wide-character text using Unicode-aware wide
// character classification.
// Parameters:
//      text - [in] Wide text to normalize.
// Returns:
//      Lowercase copy of the input.
//==============================================================================
std::wstring to_lower_copy(std::wstring_view text) {
    std::wstring result(text);

    // Lowercase every code unit so later comparisons can be case-insensitive.
    for (wchar_t& value : result) {
        value = static_cast<wchar_t>(std::towlower(static_cast<wint_t>(value)));
    }

    return result;
}

//==============================================================================
// Function: to_lower_ascii
// Description:
// Produces a lowercase byte-wise copy of the input using ASCII rules.
// Parameters:
//      text - [in] Text to normalize.
// Returns:
//      Lowercase byte-wise copy of the input.
//==============================================================================
std::string to_lower_ascii(std::string_view text) {
    std::string result(text);

    // Lowercase each byte to simplify case-insensitive HTML and URL matching.
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char value) {
        return static_cast<char>(std::tolower(value));
    });

    return result;
}

//==============================================================================
// Function: trim_copy
// Description:
// Removes leading and trailing ASCII whitespace from a narrow string.
// Parameters:
//      text - [in] Text to trim.
// Returns:
//      Trimmed string copy.
//==============================================================================
std::string trim_copy(std::string_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();

    // Trim ASCII whitespace from the beginning of the input.
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])) != 0) {
        ++begin;
    }

    // Trim ASCII whitespace from the end of the input.
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }

    return std::string(text.substr(begin, end - begin));
}

//==============================================================================
// Function: trim_copy
// Description:
// Removes leading and trailing Unicode whitespace from a wide string.
// Parameters:
//      text - [in] Wide-character text to trim.
// Returns:
//      Trimmed wide-string copy.
//==============================================================================
std::wstring trim_copy(std::wstring_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();

    // Trim Unicode whitespace from the beginning of the wide string.
    while (begin < end && std::iswspace(static_cast<wint_t>(text[begin])) != 0) {
        ++begin;
    }

    // Trim Unicode whitespace from the end of the wide string.
    while (end > begin && std::iswspace(static_cast<wint_t>(text[end - 1])) != 0) {
        --end;
    }

    return std::wstring(text.substr(begin, end - begin));
}

//==============================================================================
// Function: collapse_whitespace
// Description:
// Replaces runs of ASCII whitespace with single spaces and trims outer
// whitespace.
// Parameters:
//      text - [in] Text to normalize.
// Returns:
//      Compacted text with normalized spacing.
//==============================================================================
std::string collapse_whitespace(std::string_view text) {
    std::string result;
    result.reserve(text.size());

    bool previous_was_space = false;

    // Stream the input once and emit at most one space for every whitespace run.
    for (const unsigned char value : text) {
        if (std::isspace(value) != 0) {
            if (!result.empty() && !previous_was_space) {
                result.push_back(' ');
            }
            previous_was_space = true;
            continue;
        }

        result.push_back(static_cast<char>(value));
        previous_was_space = false;
    }

    return trim_copy(result);
}

//==============================================================================
// Function: split_list
// Description:
// Splits a comma- or semicolon-separated narrow string into trimmed list items.
// Parameters:
//      text - [in] Delimited list text.
// Returns:
//      Non-empty trimmed items.
//==============================================================================
std::vector<std::string> split_list(std::string_view text) {
    std::vector<std::string> result;
    std::size_t begin = 0;

    // Walk delimiter boundaries manually so empty items can be skipped cheaply.
    while (begin <= text.size()) {
        const std::size_t end = text.find_first_of(",;", begin);
        const std::size_t length =
            (end == std::string_view::npos) ? (text.size() - begin) : (end - begin);

        std::string token = trim_copy(text.substr(begin, length));
        if (!token.empty()) {
            result.push_back(std::move(token));
        }

        if (end == std::string_view::npos) {
            break;
        }
        begin = end + 1;
    }

    return result;
}

//==============================================================================
// Function: split_list
// Description:
// Splits a comma- or semicolon-separated wide string into trimmed UTF-8 list
// items.
// Parameters:
//      text - [in] Delimited wide-character list text.
// Returns:
//      Non-empty trimmed items encoded as UTF-8.
//==============================================================================
std::vector<std::string> split_list(std::wstring_view text) {
    std::vector<std::string> result;
    std::size_t begin = 0;

    // Walk delimiter boundaries manually so Unicode command-line lists are normalized consistently.
    while (begin <= text.size()) {
        const std::size_t end = text.find_first_of(L",;", begin);
        const std::size_t length =
            (end == std::wstring_view::npos) ? (text.size() - begin) : (end - begin);

        std::wstring token = trim_copy(text.substr(begin, length));
        if (!token.empty()) {
            result.push_back(wide_to_utf8(token));
        }

        if (end == std::wstring_view::npos) {
            break;
        }
        begin = end + 1;
    }

    return result;
}

//==============================================================================
// Function: append_codepoint_as_utf8
// Description:
// Encodes a Unicode code point as UTF-8 and appends it to the destination
// string.
// Parameters:
//      codepoint - [in] Unicode scalar value to encode.
//      output    - [in,out] Destination UTF-8 buffer.
//==============================================================================
void append_codepoint_as_utf8(std::uint32_t codepoint, std::string& output) {
    // Encode ASCII values as a single byte to keep the common path fast.
    if (codepoint <= 0x7F) {
        output.push_back(static_cast<char>(codepoint));
        return;
    }

    // Encode two-byte sequences for Latin and other compact ranges.
    if (codepoint <= 0x7FF) {
        output.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        return;
    }

    // Encode three-byte sequences for BMP values outside ASCII.
    if (codepoint <= 0xFFFF) {
        output.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        return;
    }

    // Encode four-byte sequences for supplementary-plane Unicode values.
    if (codepoint <= 0x10FFFF) {
        output.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

//==============================================================================
// Function: tokenize_words
// Description:
// Splits UTF-8 text into lowercase word tokens suitable for frequency
// analysis.
// Parameters:
//      text - [in] UTF-8 text to tokenize.
// Returns:
//      Lowercase UTF-8 words extracted from the input text.
//==============================================================================
std::vector<std::string> tokenize_words(std::string_view text) {
    std::vector<std::string> result;
    const std::wstring wide_text = utf8_to_wide(text);
    std::wstring token;

    // Walk the decoded wide text so Unicode letters and digits are recognized properly.
    for (const wchar_t value : wide_text) {
        if (std::iswalnum(value) != 0) {
            token.push_back(static_cast<wchar_t>(std::towlower(value)));
            continue;
        }

        // Flush the current token whenever a non-word separator is encountered.
        if (!token.empty()) {
            result.push_back(wide_to_utf8(token));
            token.clear();
        }
    }

    // Flush the trailing token when the text ends with a word character.
    if (!token.empty()) {
        result.push_back(wide_to_utf8(token));
    }

    return result;
}

}  // namespace webspider::support

