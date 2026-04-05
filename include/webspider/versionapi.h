//==============================================================================
// File: include/webspider/versionapi.h
// Description:
// Public version helpers that identify the shipped WebSpider SDK generation
// and semantic library version.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

namespace webspider {

//==============================================================================
// Constant: kVersionMajor
// Description:
// Major semantic version of the shipped WebSpider library.
//==============================================================================
inline constexpr int kVersionMajor = 1;

//==============================================================================
// Constant: kVersionMinor
// Description:
// Minor semantic version of the shipped WebSpider library.
//==============================================================================
inline constexpr int kVersionMinor = 0;

//==============================================================================
// Constant: kVersionPatch
// Description:
// Patch semantic version of the shipped WebSpider library.
//==============================================================================
inline constexpr int kVersionPatch = 0;

//==============================================================================
// Constant: kApiGeneration
// Description:
// Public SDK generation identifier kept stable for major integration changes.
//==============================================================================
inline constexpr int kApiGeneration = 1;

//==============================================================================
// Function: version_major
// Description:
// Returns the major semantic version of the WebSpider library.
// Returns:
//      Major version number.
//==============================================================================
int version_major() noexcept;

//==============================================================================
// Function: version_minor
// Description:
// Returns the minor semantic version of the WebSpider library.
// Returns:
//      Minor version number.
//==============================================================================
int version_minor() noexcept;

//==============================================================================
// Function: version_patch
// Description:
// Returns the patch semantic version of the WebSpider library.
// Returns:
//      Patch version number.
//==============================================================================
int version_patch() noexcept;

//==============================================================================
// Function: api_generation
// Description:
// Returns the public SDK generation identifier used for integration guidance.
// Returns:
//      SDK generation number.
//==============================================================================
int api_generation() noexcept;

//==============================================================================
// Function: version_string
// Description:
// Returns the semantic version string of the WebSpider library.
// Returns:
//      Zero-terminated semantic version string.
//==============================================================================
const char* version_string() noexcept;

}  // namespace webspider
