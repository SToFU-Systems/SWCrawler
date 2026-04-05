//==============================================================================
// File: app/processrun.cpp
// Description:
// Implements the optional CLI multiprocess runner that shards seed URLs across
// child processes and merges their partial crawl results.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <future>
#include <random>
#include <stdexcept>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#include <process.h>
#endif

// Public headers
#include "webspider/crawlapi.h"

// Project headers
#include "app/processdata.h"
#include "app/processrun.h"
#include "support/stopwatch.h"
#include "support/texttools.h"
#include "support/urltools.h"

namespace webspider::app {

namespace {

//==============================================================================
// Function: set_error_message
// Description:
// Stores an error message only when the caller supplied a destination buffer.
//==============================================================================
void set_error_message(std::string* error_message, std::string_view message) {
    if (error_message != nullptr) {
        *error_message = std::string(message);
    }
}

//==============================================================================
// Function: normalize_seed_urls
// Description:
// Normalizes, validates, and deduplicates seed URLs before process sharding.
//==============================================================================
std::vector<std::string> normalize_seed_urls(const CrawlRequest& request) {
    std::vector<std::string> normalized_seeds;
    normalized_seeds.reserve(request.seed_urls.size());

    for (const std::string& seed_url : request.seed_urls) {
        const std::string normalized_url = support::normalize_url(seed_url);
        if (support::is_supported_url(normalized_url)) {
            normalized_seeds.push_back(normalized_url);
        }
    }

    std::sort(normalized_seeds.begin(), normalized_seeds.end());
    normalized_seeds.erase(
        std::unique(normalized_seeds.begin(), normalized_seeds.end()),
        normalized_seeds.end());
    return normalized_seeds;
}

//==============================================================================
// Function: build_seed_shards
// Description:
// Splits normalized seed URLs into near-even round-robin shards for child
// worker processes.
//==============================================================================
std::vector<std::vector<std::string>> build_seed_shards(
    const std::vector<std::string>& seed_urls,
    std::size_t shard_count) {
    std::vector<std::vector<std::string>> shards(shard_count);

    for (std::size_t index = 0; index < seed_urls.size(); ++index) {
        shards[index % shard_count].push_back(seed_urls[index]);
    }

    shards.erase(
        std::remove_if(shards.begin(), shards.end(), [](const std::vector<std::string>& shard) {
            return shard.empty();
        }),
        shards.end());
    return shards;
}

//==============================================================================
// Function: split_max_pages
// Description:
// Distributes the global page budget approximately evenly across child
// processes so the total fan-out stays bounded.
//==============================================================================
std::size_t split_max_pages(std::size_t total_pages, std::size_t shard_index, std::size_t shard_count) {
    if (shard_count == 0U) {
        return std::max<std::size_t>(1U, total_pages);
    }

    const std::size_t safe_total = std::max<std::size_t>(1U, total_pages);
    const std::size_t base = safe_total / shard_count;
    const std::size_t remainder = safe_total % shard_count;
    return std::max<std::size_t>(1U, base + (shard_index < remainder ? 1U : 0U));
}

//==============================================================================
// Function: build_child_request
// Description:
// Creates one child-process request from the shared parent request plus one
// shard of normalized seeds.
//==============================================================================
CrawlRequest build_child_request(
    const CrawlRequest& parent_request,
    const std::vector<std::string>& shard_seed_urls,
    std::size_t shard_index,
    std::size_t shard_count) {
    CrawlRequest child_request = parent_request;
    child_request.seed_urls = shard_seed_urls;
    child_request.process_count = 1U;
    child_request.max_pages = split_max_pages(parent_request.max_pages, shard_index, shard_count);
    return child_request;
}

//==============================================================================
// Function: make_temp_directory
// Description:
// Creates a unique temporary working directory for multiprocess request and
// result files.
//==============================================================================
std::filesystem::path make_temp_directory() {
    const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    std::random_device random_device;
    std::mt19937_64 generator(
        (static_cast<std::uint64_t>(timestamp) << 1U) ^ static_cast<std::uint64_t>(random_device()));

    const std::filesystem::path temp_root = std::filesystem::temp_directory_path();
    for (std::size_t attempt = 0; attempt < 32U; ++attempt) {
        const std::uint64_t nonce = generator();
        const std::filesystem::path candidate =
            temp_root / ("webspider-process-" + std::to_string(timestamp) + "-" + std::to_string(nonce));
        std::error_code error;
        if (std::filesystem::create_directory(candidate, error)) {
            return candidate;
        }
    }

    throw std::runtime_error("Unable to create a temporary multiprocess directory.");
}

#if defined(_WIN32)

//==============================================================================
// Function: run_child_process
// Description:
// Launches one child CLI worker process on Windows and waits for its exit
// code.
//==============================================================================
int run_child_process(
    const std::filesystem::path& executable_path,
    const std::filesystem::path& request_path,
    const std::filesystem::path& result_path) {
    const std::vector<std::wstring> arguments = {
        executable_path.native(),
        L"--process-request",
        request_path.native(),
        L"--process-result",
        result_path.native()
    };

    std::vector<const wchar_t*> raw_arguments;
    raw_arguments.reserve(arguments.size() + 1U);
    for (const std::wstring& argument : arguments) {
        raw_arguments.push_back(argument.c_str());
    }

    raw_arguments.push_back(nullptr);
    return static_cast<int>(_wspawnv(_P_WAIT, executable_path.c_str(), raw_arguments.data()));
}

#else

//==============================================================================
// Function: quote_posix_argument
// Description:
// Escapes one shell argument for Unix-like command execution.
//==============================================================================
std::string quote_posix_argument(std::string_view value) {
    std::string quoted = "'";
    for (const char character : value) {
        if (character == '\'') {
            quoted += "'\"'\"'";
        } else {
            quoted.push_back(character);
        }
    }

    quoted.push_back('\'');
    return quoted;
}

//==============================================================================
// Function: run_child_process
// Description:
// Launches one child CLI worker process on Unix-like hosts and waits for its
// exit code.
//==============================================================================
int run_child_process(
    const std::filesystem::path& executable_path,
    const std::filesystem::path& request_path,
    const std::filesystem::path& result_path) {
    const std::string command =
        quote_posix_argument(support::path_to_utf8(executable_path)) +
        " --process-request " + quote_posix_argument(support::path_to_utf8(request_path)) +
        " --process-result " + quote_posix_argument(support::path_to_utf8(result_path));
    return std::system(command.c_str());
}

#endif

}  // namespace

//==============================================================================
// Function: should_run_multi_process
// Description:
// Returns whether the CLI should switch to the multiprocess orchestration
// path.
//==============================================================================
bool should_run_multi_process(const CrawlRequest& request) {
    return request.process_count > 1U;
}

//==============================================================================
// Function: run_multi_process
// Description:
// Executes the crawl in multiple child processes, then merges all partial
// results into one final output.
//==============================================================================
bool run_multi_process(
    const CrawlRequest& request,
    const std::filesystem::path& executable_path,
    CrawlResult* result,
    std::string* error_message) {
    if (result == nullptr) {
        set_error_message(error_message, "The result output pointer is null.");
        return false;
    }

    try {
        const std::vector<std::string> normalized_seeds = normalize_seed_urls(request);
        if (normalized_seeds.empty()) {
            set_error_message(error_message, "No valid seed URLs were available for multiprocess execution.");
            return false;
        }

        const std::size_t requested_processes = std::max<std::size_t>(1U, request.process_count);
        const std::size_t shard_count = std::min(requested_processes, normalized_seeds.size());
        if (shard_count <= 1U) {
            *result = crawl_now(request);
            set_error_message(error_message, "");
            return true;
        }

        support::Stopwatch stopwatch;
        const std::filesystem::path temp_directory = make_temp_directory();
        const auto cleanup = [&temp_directory] {
            std::error_code error;
            std::filesystem::remove_all(temp_directory, error);
        };

        const std::vector<std::vector<std::string>> seed_shards = build_seed_shards(normalized_seeds, shard_count);
        std::vector<std::filesystem::path> result_files;
        std::vector<std::future<int>> child_futures;
        result_files.reserve(seed_shards.size());
        child_futures.reserve(seed_shards.size());

        // Materialize all child request files before any process starts so every worker sees stable input.
        for (std::size_t index = 0; index < seed_shards.size(); ++index) {
            const CrawlRequest child_request =
                build_child_request(request, seed_shards[index], index, seed_shards.size());
            const std::filesystem::path request_path =
                temp_directory / ("request_" + std::to_string(index) + ".bin");
            const std::filesystem::path result_path =
                temp_directory / ("result_" + std::to_string(index) + ".bin");

            if (!write_request_data(request_path, child_request)) {
                cleanup();
                set_error_message(error_message, "Unable to write a child process request file.");
                return false;
            }

            result_files.push_back(result_path);
            child_futures.push_back(std::async(std::launch::async, [executable_path, request_path, result_path] {
                return run_child_process(executable_path, request_path, result_path);
            }));
        }

        for (std::size_t index = 0; index < child_futures.size(); ++index) {
            const int exit_code = child_futures[index].get();
            if (exit_code != 0) {
                cleanup();
                set_error_message(
                    error_message,
                    "A child crawl process exited with a non-zero status code: " + std::to_string(exit_code) + ".");
                return false;
            }
        }

        std::vector<CrawlResult> partial_results;
        partial_results.reserve(result_files.size());
        for (const std::filesystem::path& result_file : result_files) {
            CrawlResult partial_result;
            if (!read_result_data(result_file, &partial_result)) {
                cleanup();
                set_error_message(error_message, "Unable to read a child process result file.");
                return false;
            }

            partial_results.push_back(std::move(partial_result));
        }

        *result = merge_results(partial_results, stopwatch.elapsed_ms());
        cleanup();
        set_error_message(error_message, "");
        return true;
    } catch (const std::exception& error) {
        set_error_message(error_message, error.what());
        return false;
    } catch (...) {
        set_error_message(error_message, "An unknown multiprocess execution error occurred.");
        return false;
    }
}

}  // namespace webspider::app
