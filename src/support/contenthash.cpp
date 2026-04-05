//==============================================================================
// File: support/contenthash.cpp
// Description:
// Implements the fast non-cryptographic hashing routine used by the crawler to
// suppress duplicate pages.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Project headers
#include "support/contenthash.h"

namespace webspider::support {

//==============================================================================
// Function: fnv1a64
// Description:
// Computes the FNV-1a hash over the provided text so duplicate page bodies can
// be detected without storing expensive secondary copies.
// Parameters:
//      text - [in] UTF-8 text to hash.
// Returns:
//      The computed 64-bit hash value.
//==============================================================================
std::uint64_t fnv1a64(std::string_view text) {
    constexpr std::uint64_t kOffsetBasis = 14695981039346656037ull;
    constexpr std::uint64_t kPrime = 1099511628211ull;

    // Seed the hash with the standard FNV offset basis before streaming bytes.
    std::uint64_t hash = kOffsetBasis;

    // Mix each byte into the rolling hash using the FNV-1a multiply step.
    for (const unsigned char value : text) {
        hash ^= value;
        hash *= kPrime;
    }

    return hash;
}

}  // namespace webspider::support

