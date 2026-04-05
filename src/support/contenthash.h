//==============================================================================
// File: support/contenthash.h
// Description:
// Declares hashing helpers used to detect duplicate page content efficiently.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <cstdint>
#include <string_view>

namespace webspider::support {

//==============================================================================
// Function: fnv1a64
// Description:
// Computes a compact 64-bit FNV-1a hash suitable for fast in-memory content
// deduplication inside the crawler.
// Parameters:
//      text - [in] UTF-8 text to hash.
// Returns:
//      The computed 64-bit hash value.
//==============================================================================
std::uint64_t fnv1a64(std::string_view text);

}  // namespace webspider::support

