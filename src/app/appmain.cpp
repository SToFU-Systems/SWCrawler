//==============================================================================
// File: src/app/appmain.cpp
// Description:
// Implements the optional WebSpider command-line frontend that consumes the
// public library API and writes a human-readable crawl report.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

// Public headers
#include "webspider/webspider.h"

// Project headers
#include "app/processdata.h"
#include "app/processrun.h"
#include "support/cliparser.h"
#include "support/consolesetup.h"
#include "support/texttools.h"

namespace {

//==============================================================================
// Function: build_request
// Description:
// Converts parsed CLI options into the public crawl request model consumed by
// the reusable WebSpider library.
// Parameters:
//      options - [in] Parsed command-line options.
// Returns:
//      Fully populated crawl request ready for validation and execution.
//==============================================================================
webspider::CrawlRequest build_request(
    const webspider::support::CommandLineOptions& options) {
    webspider::CrawlRequest request;

    // Copy the parsed options one-for-one so the CLI stays a thin wrapper over the library API.
    request.seed_urls = options.seed_urls;
    request.report_file = options.report_file;
    request.max_depth = options.max_depth;
    request.worker_count = options.worker_count;
    request.process_count = options.process_count;
    request.max_pages = options.max_pages;
    request.store_html_source = options.store_html_source;
    request.http = options.http;
    request.filters = options.filters;
    request.scope = options.scope;
    return request;
}

//==============================================================================
// Function: resolve_executable_path
// Description:
// Converts a narrow executable argument into an absolute filesystem path for
// child-process orchestration.
// Parameters:
//      argv0 - [in] Raw executable path from argv[0].
// Returns:
//      Absolute normalized executable path, or an empty path when unavailable.
//==============================================================================
std::filesystem::path resolve_executable_path(const char* argv0) {
    if (argv0 == nullptr || std::string(argv0).empty()) {
        return {};
    }

    std::filesystem::path executable_path(argv0);
    if (executable_path.is_relative()) {
        executable_path = std::filesystem::absolute(executable_path);
    }

    return executable_path.lexically_normal();
}

//==============================================================================
// Function: resolve_executable_path
// Description:
// Converts a wide executable argument into an absolute filesystem path for
// child-process orchestration on Unicode-aware hosts.
// Parameters:
//      argv0 - [in] Raw executable path from argv[0].
// Returns:
//      Absolute normalized executable path, or an empty path when unavailable.
//==============================================================================
std::filesystem::path resolve_executable_path(const wchar_t* argv0) {
    if (argv0 == nullptr || std::wstring(argv0).empty()) {
        return {};
    }

    std::filesystem::path executable_path(argv0);
    if (executable_path.is_relative()) {
        executable_path = std::filesystem::absolute(executable_path);
    }

    return executable_path.lexically_normal();
}

}  // namespace

//==============================================================================
// Function: wmain/main
// Description:
// Configures console services, parses arguments, launches the library crawler,
// and writes the final human-readable report.
// Parameters:
//      argc - [in] Number of command-line arguments.
//      argv - [in] Command-line arguments.
// Returns:
//      EXIT_SUCCESS on success, otherwise EXIT_FAILURE.
//==============================================================================
#if defined(_WIN32) && defined(_MSC_VER)
int wmain(int argc, wchar_t* argv[]) {
#else
int main(int argc, char* argv[]) {
#endif
    // Disable iostream synchronization because the CLI uses only standard streams.
    std::ios::sync_with_stdio(false);

    // Apply the user-preferred locale before any user-visible text is printed.
    webspider::support::configure_console();

    // Parse the command line and abort early with help text when validation fails.
    const auto parse_result = webspider::support::parse_command_line(argc, argv);
    if (!parse_result.success) {
        std::cerr << parse_result.error_message << "\n\n";
        std::cerr << webspider::support::build_help_text();
        return EXIT_FAILURE;
    }

    // Print the help text and exit without running the crawler when requested explicitly.
    if (parse_result.options.show_help) {
        std::cout << webspider::support::build_help_text();
        return EXIT_SUCCESS;
    }

    // Tell the user which legacy switches were ignored so compatibility remains transparent.
    if (!parse_result.options.ignored_legacy_options.empty()) {
        std::cout << "Legacy options ignored:";
        for (const std::string& option : parse_result.options.ignored_legacy_options) {
            std::cout << ' ' << option;
        }
        std::cout << "\n";
    }

    // Either build the request from CLI options or load the hidden child-process payload.
    webspider::CrawlRequest request;
    if (parse_result.options.process_request_file.has_value()) {
        if (!webspider::app::read_request_data(*parse_result.options.process_request_file, &request)) {
            std::cerr << "Unable to read the child process request file.\n";
            return EXIT_FAILURE;
        }
    } else {
        request = build_request(parse_result.options);
    }

    // Build and validate the public request model before starting any network activity.
    std::string validation_error;
    if (!webspider::validate_request(request, &validation_error)) {
        std::cerr << validation_error << '\n';
        return EXIT_FAILURE;
    }

    webspider::CrawlResult result;

    try {
        // Child-process workers execute only the local crawl and write a binary result payload.
        if (parse_result.options.process_result_file.has_value()) {
            result = webspider::crawl_now(request);
            if (!webspider::app::write_result_data(*parse_result.options.process_result_file, result)) {
                std::cerr << "Unable to write the child process result file.\n";
                return EXIT_FAILURE;
            }

            return EXIT_SUCCESS;
        }

        // Parent CLI runs either directly in-process or through the multiprocess shard runner.
        if (webspider::app::should_run_multi_process(request)) {
            const std::filesystem::path executable_path = resolve_executable_path(argv[0]);
            if (executable_path.empty()) {
                std::cerr << "Unable to resolve the current executable path for multiprocess crawling.\n";
                return EXIT_FAILURE;
            }

            std::string process_error;
            if (!webspider::app::run_multi_process(request, executable_path, &result, &process_error)) {
                std::cerr << process_error << '\n';
                return EXIT_FAILURE;
            }
        } else {
            result = webspider::crawl_now(request);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }

    const std::string report_path_utf8 = webspider::support::path_to_utf8(request.report_file);

    // Persist the report and fail loudly when the output file cannot be written.
    if (!webspider::write_text_report(request, result)) {
        std::cerr << "Unable to write report to " << report_path_utf8 << ".\n";
        return EXIT_FAILURE;
    }

    // Print a short execution summary so operators can confirm the crawl outcome immediately.
    std::cout << "Done.\n";
    std::cout << "Seed URLs: " << request.seed_urls.size() << '\n';
    std::cout << "Threads: " << request.worker_count << '\n';
    std::cout << "Processes: " << request.process_count << '\n';
    std::cout << "Accepted pages: " << result.metrics.completed_pages << '\n';
    std::cout << "Scheduled URLs: " << result.metrics.scheduled_urls << '\n';
    std::cout << "Failed requests: " << result.metrics.failed_requests << '\n';
    std::cout << "Elapsed (ms): " << result.elapsed_ms << '\n';
    std::cout << "Report: " << report_path_utf8 << '\n';
    return EXIT_SUCCESS;
}

