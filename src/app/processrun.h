//==============================================================================
// File: app/processrun.h
// Description:
// Declares the optional CLI multiprocess execution helpers that shard a crawl
// request across child processes and merge their results back together.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

#include <filesystem>
#include <string>

namespace webspider::app {

//==============================================================================
// Function: should_run_multi_process
// Description:
// Returns whether the CLI should switch from direct in-process crawling to the
// child-process orchestration path.
// Parameters:
//      request - [in] Crawl request under evaluation.
// Returns:
//      true when the multiprocess runner should be used, otherwise false.
//==============================================================================
bool should_run_multi_process(const CrawlRequest& request);

//==============================================================================
// Function: run_multi_process
// Description:
// Executes a crawl request through one or more child CLI worker processes and
// merges their partial results into one final result.
// Parameters:
//      request          - [in] Crawl request to execute.
//      executable_path  - [in] Path to the current CLI executable.
//      result           - [out] Destination merged crawl result.
//      error_message    - [out,optional] Human-readable failure description.
// Returns:
//      true when the multiprocess run completed successfully, otherwise false.
//==============================================================================
bool run_multi_process(
    const CrawlRequest& request,
    const std::filesystem::path& executable_path,
    CrawlResult* result,
    std::string* error_message = nullptr);

}  // namespace webspider::app
