//==============================================================================
// File: platform/curlruntime.cpp
// Description:
// Implements shared libcurl bootstrap logic and CA bundle discovery for the
// cross-platform HTTP layer.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <array>
#include <cstdlib>
#include <mutex>
#include <system_error>
#include <vector>

// Third-party headers
#include <curl/curl.h>

// Project headers
#include "platform/curlruntime.h"

namespace webspider::platform {

namespace {

std::once_flag g_curl_init_once;
CURLcode g_curl_init_result = CURLE_OK;

//==============================================================================
// Function: read_env_directory
// Description:
// Reads an environment variable and converts it to a filesystem path when the
// variable is set to a non-empty value.
// Parameters:
//      name - [in] Environment variable name.
// Returns:
//      The variable contents as a path, or std::nullopt when unavailable.
//==============================================================================
std::optional<std::filesystem::path> read_env_directory(const char* name) {
#if defined(_MSC_VER)
    // Use the secure CRT API on MSVC so the temporary buffer ownership is explicit.
    char* value = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&value, &length, name) != 0 || value == nullptr || length == 0U ||
        *value == '\0') {
        std::free(value);
        return std::nullopt;
    }

    const std::filesystem::path result(value);
    std::free(value);
    return result;
#else
    // Use the portable getenv path on non-MSVC toolchains.
    const char* value = std::getenv(name);
    if (value == nullptr || *value == '\0') {
        return std::nullopt;
    }

    return std::filesystem::path(value);
#endif
}

//==============================================================================
// Function: read_env_path
// Description:
// Returns an environment-specified path only when it points to an existing
// regular file.
// Parameters:
//      name - [in] Environment variable name.
// Returns:
//      Valid file path from the environment, or std::nullopt.
//==============================================================================
std::optional<std::filesystem::path> read_env_path(const char* name) {
    // Reuse the generic environment reader and then validate the file on disk.
    const auto path = read_env_directory(name);
    if (!path || !std::filesystem::is_regular_file(*path)) {
        return std::nullopt;
    }

    return path;
}

//==============================================================================
// Function: append_candidate_if_exists
// Description:
// Appends a CA bundle candidate to the output list when the referenced file
// exists.
// Parameters:
//      candidates - [in,out] Candidate list being built.
//      path       - [in] Candidate path to validate and append.
//==============================================================================
void append_candidate_if_exists(
    std::vector<std::filesystem::path>& candidates,
    const std::filesystem::path& path) {
    // Keep only files that exist so downstream code can trust the returned path.
    if (!path.empty() && std::filesystem::is_regular_file(path)) {
        candidates.push_back(path);
    }
}

//==============================================================================
// Function: build_known_ca_bundle_paths
// Description:
// Collects platform-specific CA bundle file candidates from well-known
// installation locations.
// Returns:
//      Candidate CA bundle paths that exist on the current machine.
//==============================================================================
std::vector<std::filesystem::path> build_known_ca_bundle_paths() {
    std::vector<std::filesystem::path> candidates;

#ifdef _WIN32
    // Inspect common Windows tool distributions that ship a CA bundle with curl.
    if (const auto program_files = read_env_directory("ProgramFiles")) {
        append_candidate_if_exists(
            candidates,
            *program_files / "Git" / "mingw64" / "etc" / "ssl" / "certs" / "ca-bundle.crt");
        append_candidate_if_exists(
            candidates,
            *program_files / "Git" / "usr" / "ssl" / "certs" / "ca-bundle.crt");
        append_candidate_if_exists(
            candidates,
            *program_files / "R" / "R-4.5.3" / "etc" / "curl-ca-bundle.crt");
        append_candidate_if_exists(
            candidates,
            *program_files / "R" / "R-4.5.2" / "etc" / "curl-ca-bundle.crt");
    }

    // Inspect Conan package build trees because development environments often cache CA bundles there.
    if (const auto user_profile = read_env_directory("USERPROFILE")) {
        const std::filesystem::path conan_build_root = *user_profile / ".conan2" / "p" / "b";
        std::error_code error;
        if (std::filesystem::is_directory(conan_build_root, error)) {
            for (const auto& entry : std::filesystem::directory_iterator(conan_build_root, error)) {
                if (error) {
                    break;
                }

                append_candidate_if_exists(candidates, entry.path() / "p" / "res" / "cacert.pem");
            }
        }
    }
#else
    // Probe standard Unix CA bundle locations used by common distributions.
    static const std::array<std::filesystem::path, 4> kUnixPaths = {
        std::filesystem::path("/etc/ssl/certs/ca-certificates.crt"),
        std::filesystem::path("/etc/pki/tls/certs/ca-bundle.crt"),
        std::filesystem::path("/etc/ssl/cert.pem"),
        std::filesystem::path("/usr/local/etc/openssl/cert.pem"),
    };

    for (const auto& path : kUnixPaths) {
        append_candidate_if_exists(candidates, path);
    }
#endif

    return candidates;
}

}  // namespace

//==============================================================================
// Function: ensure_curl_global_init
// Description:
// Initializes libcurl global state once for the lifetime of the process.
// Returns:
//      true when global initialization succeeded, otherwise false.
//==============================================================================
bool ensure_curl_global_init() {
    // Guard libcurl global initialization because the API must only run once.
    std::call_once(g_curl_init_once, [] {
        g_curl_init_result = curl_global_init(CURL_GLOBAL_DEFAULT);
    });

    return g_curl_init_result == CURLE_OK;
}

//==============================================================================
// Function: detect_ca_bundle_path
// Description:
// Resolves the best available CA bundle by checking explicit environment
// overrides first and then platform-specific fallback locations.
// Returns:
//      A CA bundle path when one was found, otherwise std::nullopt.
//==============================================================================
std::optional<std::filesystem::path> detect_ca_bundle_path() {
    static const std::array<const char*, 3> kEnvironmentVariables = {
        "WEBSPIDER_CA_BUNDLE",
        "CURL_CA_BUNDLE",
        "SSL_CERT_FILE"
    };

    // Respect explicit environment overrides before probing machine-specific defaults.
    for (const char* name : kEnvironmentVariables) {
        if (const auto path = read_env_path(name)) {
            return path;
        }
    }

    // Fall back to known installation paths when no override is present.
    const auto known_paths = build_known_ca_bundle_paths();
    if (!known_paths.empty()) {
        return known_paths.front();
    }

    return std::nullopt;
}

}  // namespace webspider::platform

