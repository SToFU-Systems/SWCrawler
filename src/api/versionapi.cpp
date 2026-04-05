//==============================================================================
// File: api/versionapi.cpp
// Description:
// Implements the public version helpers exposed by the WebSpider library.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Project headers
#include "webspider/versionapi.h"

namespace webspider {

namespace {

//==============================================================================
// Constant: kVersionString
// Description:
// Stable semantic version string returned by the version API.
//==============================================================================
constexpr char kVersionString[] = "1.0.0";

}  // namespace

//==============================================================================
// Function: version_major
// Description:
// Returns the major semantic version of the WebSpider library.
//==============================================================================
int version_major() noexcept {
    return kVersionMajor;
}

//==============================================================================
// Function: version_minor
// Description:
// Returns the minor semantic version of the WebSpider library.
//==============================================================================
int version_minor() noexcept {
    return kVersionMinor;
}

//==============================================================================
// Function: version_patch
// Description:
// Returns the patch semantic version of the WebSpider library.
//==============================================================================
int version_patch() noexcept {
    return kVersionPatch;
}

//==============================================================================
// Function: api_generation
// Description:
// Returns the public SDK generation identifier used for integration guidance.
//==============================================================================
int api_generation() noexcept {
    return kApiGeneration;
}

//==============================================================================
// Function: version_string
// Description:
// Returns the semantic version string of the WebSpider library.
//==============================================================================
const char* version_string() noexcept {
    return kVersionString;
}

}  // namespace webspider
