//==============================================================================
// File: support/cliparser.h
// Description:
// Declares the command-line model and parsing helpers used by the WebSpider
// command-line executable.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include "webspider/crawlmodels.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace webspider::support {

//==============================================================================
// Struct: CommandLineOptions
// Description:
// Stores the normalized command-line options consumed by the WebSpider CLI.
//==============================================================================
struct CommandLineOptions {
    std::vector<std::string> seed_urls;
    std::filesystem::path report_file = "report.txt";
    std::size_t max_depth = 2;
    std::size_t worker_count = 0;
    std::size_t process_count = 1;
    std::size_t max_pages = 256;
    bool store_html_source = true;
    HttpOptions http;
    CrawlFilters filters;
    CrawlScope scope;
    std::optional<std::filesystem::path> process_request_file;
    std::optional<std::filesystem::path> process_result_file;
    std::vector<std::string> ignored_legacy_options;
    bool show_help = false;
};

//==============================================================================
// Struct: CommandLineParseResult
// Description:
// Represents the outcome of parsing and validating the application command
// line.
//==============================================================================
struct CommandLineParseResult {
    bool success = false;
    std::string error_message;
    CommandLineOptions options;
};

//==============================================================================
// Function: parse_command_line
// Description:
// Parses a narrow-character argument vector into a structured options object.
//==============================================================================
CommandLineParseResult parse_command_line(int argc, char* argv[]);

//==============================================================================
// Function: parse_command_line
// Description:
// Parses a wide-character argument vector into a structured options object.
//==============================================================================
CommandLineParseResult parse_command_line(int argc, wchar_t* argv[]);

//==============================================================================
// Function: build_help_text
// Description:
// Builds the help text shown for invalid arguments and explicit help requests.
//==============================================================================
std::string build_help_text();

}  // namespace webspider::support

