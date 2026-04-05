//==============================================================================
// File: platform/httpfetch.h
// Description:
// Declares the libcurl-backed HTTP client used by crawler workers to download
// page content.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

#include <optional>
#include <string>
#include <string_view>

namespace webspider {

//==============================================================================
// Class: HttpClient
// Description:
// Wraps a libcurl easy handle and exposes a small download API tailored to the
// crawler worker threads.
//==============================================================================
class HttpClient {
public:
    //==========================================================================
    // Function: HttpClient
    // Description:
    // Creates a client instance configured with the supplied HTTP options.
    // Parameters:
    //      options - [in] Request and TLS options for outbound fetches.
    //==========================================================================
    explicit HttpClient(HttpOptions options);

    //==========================================================================
    // Function: ~HttpClient
    // Description:
    // Releases the underlying libcurl easy handle owned by this client.
    //==========================================================================
    ~HttpClient();

    //==========================================================================
    // Function: HttpClient
    // Description:
    // Copy construction is disabled because each client owns a unique libcurl
    // easy handle.
    //==========================================================================
    HttpClient(const HttpClient&) = delete;

    //==========================================================================
    // Function: operator=
    // Description:
    // Copy assignment is disabled because each client owns a unique libcurl
    // easy handle.
    //==========================================================================
    HttpClient& operator=(const HttpClient&) = delete;

    //==========================================================================
    // Function: download
    // Description:
    // Downloads the supplied URL, follows redirects when configured, and
    // optionally reports the final effective URL after redirection.
    // Parameters:
    //      url           - [in] URL to request.
    //      effective_url - [out,optional] Final resolved URL after redirects.
    // Returns:
    //      Response body on success, or std::nullopt on failure.
    //==========================================================================
    [[nodiscard]] std::optional<std::string> download(
        std::string_view url,
        std::string* effective_url = nullptr) const;

private:
    void* handle_ = nullptr;
    HttpOptions options_;
};

}  // namespace webspider

