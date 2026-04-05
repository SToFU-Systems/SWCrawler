//==============================================================================
// File: platform/curlruntime.h
// Description:
// Declares small helpers that initialize libcurl once per process and discover
// usable CA bundle locations for HTTPS verification.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <filesystem>
#include <optional>

namespace webspider::platform {

//==============================================================================
// Function: ensure_curl_global_init
// Description:
// Initializes libcurl global state exactly once for the current process.
// Returns:
//      true when libcurl global initialization succeeded, otherwise false.
//==============================================================================
bool ensure_curl_global_init();

//==============================================================================
// Function: detect_ca_bundle_path
// Description:
// Tries to discover a CA bundle file that libcurl can use for HTTPS peer
// verification when the platform does not expose one automatically.
// Returns:
//      A discovered CA bundle path when available, otherwise std::nullopt.
//==============================================================================
std::optional<std::filesystem::path> detect_ca_bundle_path();

}  // namespace webspider::platform

