//==============================================================================
// File: app/processdata.h
// Description:
// Declares helpers that serialize crawl requests and results for the
// multiprocess command-line frontend and merge child-process outputs back into
// one final crawl result.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace webspider::app {

//==============================================================================
// Function: write_request_data
// Description:
// Serializes a crawl request into a binary file that can be consumed by a
// child worker process.
// Parameters:
//      file_path - [in] Destination binary file path.
//      request   - [in] Request payload to serialize.
// Returns:
//      true when the file was written successfully, otherwise false.
//==============================================================================
bool write_request_data(const std::filesystem::path& file_path, const CrawlRequest& request);

//==============================================================================
// Function: read_request_data
// Description:
// Deserializes a crawl request previously written for a child worker process.
// Parameters:
//      file_path - [in] Source binary file path.
//      request   - [out] Destination request object.
// Returns:
//      true when the request was read successfully, otherwise false.
//==============================================================================
bool read_request_data(const std::filesystem::path& file_path, CrawlRequest* request);

//==============================================================================
// Function: write_result_data
// Description:
// Serializes a crawl result produced by a child worker process.
// Parameters:
//      file_path - [in] Destination binary file path.
//      result    - [in] Result payload to serialize.
// Returns:
//      true when the file was written successfully, otherwise false.
//==============================================================================
bool write_result_data(const std::filesystem::path& file_path, const CrawlResult& result);

//==============================================================================
// Function: read_result_data
// Description:
// Deserializes a crawl result file produced by a child worker process.
// Parameters:
//      file_path - [in] Source binary file path.
//      result    - [out] Destination result object.
// Returns:
//      true when the result was read successfully, otherwise false.
//==============================================================================
bool read_result_data(const std::filesystem::path& file_path, CrawlResult* result);

//==============================================================================
// Function: merge_results
// Description:
// Merges multiple child-process crawl results into one deduplicated final
// result with recomputed top-word statistics.
// Parameters:
//      parts      - [in] Partial results produced by child processes.
//      elapsed_ms - [in] Total parent-process wall-clock duration.
// Returns:
//      Final merged crawl result.
//==============================================================================
CrawlResult merge_results(const std::vector<CrawlResult>& parts, std::uint64_t elapsed_ms);

}  // namespace webspider::app
