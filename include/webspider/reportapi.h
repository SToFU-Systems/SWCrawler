//==============================================================================
// File: include/webspider/reportapi.h
// Description:
// Public report-writing helpers for persisting crawl results to disk.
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

namespace webspider {

//==============================================================================
// Function: write_text_report
// Description:
// Writes a human-readable crawl report to the supplied file path.
// Parameters:
//      report_path - [in] Destination file path.
//      request     - [in] Crawl request that produced the result.
//      result      - [in] Crawl result to serialize.
// Returns:
//      true when the report was written successfully, otherwise false.
//==============================================================================
bool write_text_report(
    const std::filesystem::path& report_path,
    const CrawlRequest& request,
    const CrawlResult& result);

//==============================================================================
// Function: write_text_report
// Description:
// Writes a human-readable crawl report to the default path stored in the crawl
// request.
// Parameters:
//      request - [in] Crawl request that provides the report path.
//      result  - [in] Crawl result to serialize.
// Returns:
//      true when the report was written successfully, otherwise false.
//==============================================================================
bool write_text_report(const CrawlRequest& request, const CrawlResult& result);

//==============================================================================
// Function: build_request_json
// Description:
// Serializes the crawl request configuration into a UTF-8 JSON document.
// Parameters:
//      request - [in] Crawl request to serialize.
// Returns:
//      JSON representation of the request.
//==============================================================================
std::string build_request_json(const CrawlRequest& request);

//==============================================================================
// Function: build_result_json
// Description:
// Serializes the crawl result into a UTF-8 JSON document.
// Parameters:
//      result - [in] Crawl result to serialize.
// Returns:
//      JSON representation of the result.
//==============================================================================
std::string build_result_json(const CrawlResult& result);

//==============================================================================
// Function: build_json_report
// Description:
// Serializes the request and result into one UTF-8 JSON document suitable for
// automation, bindings, and offline analysis.
// Parameters:
//      request - [in] Crawl request configuration.
//      result  - [in] Crawl result to serialize.
// Returns:
//      Combined JSON report.
//==============================================================================
std::string build_json_report(const CrawlRequest& request, const CrawlResult& result);

//==============================================================================
// Function: write_request_json
// Description:
// Writes the crawl request configuration into a UTF-8 JSON file.
// Parameters:
//      file_path - [in] Destination JSON file path.
//      request   - [in] Crawl request to serialize.
// Returns:
//      true when the file was written successfully, otherwise false.
//==============================================================================
bool write_request_json(const std::filesystem::path& file_path, const CrawlRequest& request);

//==============================================================================
// Function: write_result_json
// Description:
// Writes the crawl result into a UTF-8 JSON file.
// Parameters:
//      file_path - [in] Destination JSON file path.
//      result    - [in] Crawl result to serialize.
// Returns:
//      true when the file was written successfully, otherwise false.
//==============================================================================
bool write_result_json(const std::filesystem::path& file_path, const CrawlResult& result);

//==============================================================================
// Function: write_json_report
// Description:
// Writes the crawl request and result into one UTF-8 JSON file.
// Parameters:
//      file_path - [in] Destination JSON file path.
//      request   - [in] Crawl request configuration.
//      result    - [in] Crawl result to serialize.
// Returns:
//      true when the file was written successfully, otherwise false.
//==============================================================================
bool write_json_report(
    const std::filesystem::path& file_path,
    const CrawlRequest& request,
    const CrawlResult& result);

//==============================================================================
// Function: write_csv_report
// Description:
// Writes the accepted crawl pages into a UTF-8 CSV file for spreadsheet and
// BI tooling.
// Parameters:
//      file_path - [in] Destination CSV file path.
//      result    - [in] Crawl result to serialize.
// Returns:
//      true when the file was written successfully, otherwise false.
//==============================================================================
bool write_csv_report(const std::filesystem::path& file_path, const CrawlResult& result);

}  // namespace webspider

