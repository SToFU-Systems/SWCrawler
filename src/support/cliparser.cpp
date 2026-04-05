//==============================================================================
// File: support/cliparser.cpp
// Description:
// Implements the command-line parser for the WebSpider command-line
// executable.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <optional>
#include <thread>
#include <unordered_set>

// Project headers
#include "support/cliparser.h"
#include "support/texttools.h"

namespace webspider::support {

namespace {

//==============================================================================
// Function: is_legacy_option
// Description:
// Returns whether the supplied option name belongs to the legacy interface kept
// for backward compatibility with older scripts.
//==============================================================================
bool is_legacy_option(std::string_view name) {
    static const std::unordered_set<std::string> kLegacyOptions = {
        "--mapname",
        "--chrome",
        "--screenshotfile",
        "--screenshotdelay",
        "--wndWidth",
        "--wndHeight",
        "--datadirname",
        "--cachedirname"
    };

    return kLegacyOptions.contains(std::string(name));
}

//==============================================================================
// Function: read_value
// Description:
// Reads an option value from either the '--name=value' or '--name value'
// syntax.
//==============================================================================
std::optional<std::string> read_value(
    const std::vector<std::string>& args,
    std::size_t& index,
    std::string_view name) {
    const std::string& current = args[index];
    const std::string prefix = std::string(name) + "=";
    if (current.starts_with(prefix)) {
        return current.substr(prefix.size());
    }

    if ((index + 1U) >= args.size()) {
        return std::nullopt;
    }

    ++index;
    return args[index];
}

//==============================================================================
// Function: parse_size
// Description:
// Parses a non-negative integer value into std::size_t while rejecting empty
// and partially valid strings.
//==============================================================================
std::optional<std::size_t> parse_size(std::string_view text) {
    try {
        const std::string value = trim_copy(text);
        if (value.empty()) {
            return std::nullopt;
        }

        std::size_t parsed_length = 0;
        const std::size_t parsed = std::stoull(value, &parsed_length, 10);
        if (parsed_length != value.size()) {
            return std::nullopt;
        }

        return parsed;
    } catch (...) {
        return std::nullopt;
    }
}

//==============================================================================
// Function: read_header
// Description:
// Parses a "Name: Value" header expression into the public header structure.
//==============================================================================
std::optional<HttpHeader> read_header(std::string_view text) {
    const std::string value = trim_copy(text);
    const std::size_t separator = value.find(':');
    if (separator == std::string::npos) {
        return std::nullopt;
    }

    HttpHeader header;
    header.name = trim_copy(value.substr(0, separator));
    header.value = trim_copy(value.substr(separator + 1U));
    if (header.name.empty()) {
        return std::nullopt;
    }

    return header;
}

//==============================================================================
// Function: parse_command_line_impl
// Description:
// Parses the normalized UTF-8 argument vector into validated runtime options.
//==============================================================================
CommandLineParseResult parse_command_line_impl(const std::vector<std::string>& args) {
    CommandLineParseResult result;
    result.success = false;

    for (std::size_t index = 0; index < args.size(); ++index) {
        const std::string& current = args[index];
        if (current == "--help" || current == "-h" || current == "/?") {
            result.options.show_help = true;
            continue;
        }

        if (current.starts_with("--url")) {
            const auto value = read_value(args, index, "--url");
            const std::string trimmed = value ? trim_copy(*value) : std::string();
            if (trimmed.empty()) {
                result.error_message = "The --url option requires a value.";
                return result;
            }
            result.options.seed_urls.push_back(trimmed);
            continue;
        }

        if (current.starts_with("--reportfile")) {
            const auto value = read_value(args, index, "--reportfile");
            const std::string trimmed = value ? trim_copy(*value) : std::string();
            if (trimmed.empty()) {
                result.error_message = "The --reportfile option requires a value.";
                return result;
            }
            result.options.report_file = utf8_to_path(trimmed);
            continue;
        }

        if (current.starts_with("--depth")) {
            const auto value = read_value(args, index, "--depth");
            const auto parsed = value ? parse_size(*value) : std::nullopt;
            if (!parsed) {
                result.error_message = "The --depth option requires a non-negative integer.";
                return result;
            }
            result.options.max_depth = *parsed;
            continue;
        }

        if (current.starts_with("--threads")) {
            const auto value = read_value(args, index, "--threads");
            const auto parsed = value ? parse_size(*value) : std::nullopt;
            if (!parsed) {
                result.error_message = "The --threads option requires a non-negative integer.";
                return result;
            }
            result.options.worker_count = *parsed;
            continue;
        }

        if (current.starts_with("--processes")) {
            const auto value = read_value(args, index, "--processes");
            const auto parsed = value ? parse_size(*value) : std::nullopt;
            if (!parsed || *parsed == 0U) {
                result.error_message = "The --processes option requires a positive integer.";
                return result;
            }
            result.options.process_count = *parsed;
            continue;
        }

        if (current.starts_with("--max-pages")) {
            const auto value = read_value(args, index, "--max-pages");
            const auto parsed = value ? parse_size(*value) : std::nullopt;
            if (!parsed || *parsed == 0U) {
                result.error_message = "The --max-pages option requires a positive integer.";
                return result;
            }
            result.options.max_pages = *parsed;
            continue;
        }

        if (current.starts_with("--timeout-ms")) {
            const auto value = read_value(args, index, "--timeout-ms");
            const auto parsed = value ? parse_size(*value) : std::nullopt;
            if (!parsed || *parsed == 0U || *parsed > 120000U) {
                result.error_message =
                    "The --timeout-ms option requires a value between 1 and 120000.";
                return result;
            }
            result.options.http.timeout_ms = static_cast<std::uint32_t>(*parsed);
            continue;
        }

        if (current.starts_with("--user-agent")) {
            const auto value = read_value(args, index, "--user-agent");
            const std::string trimmed = value ? trim_copy(*value) : std::string();
            if (trimmed.empty()) {
                result.error_message = "The --user-agent option requires a value.";
                return result;
            }
            result.options.http.user_agent = trimmed;
            continue;
        }

        if (current.starts_with("--max-redirects")) {
            const auto value = read_value(args, index, "--max-redirects");
            const auto parsed = value ? parse_size(*value) : std::nullopt;
            if (!parsed) {
                result.error_message = "The --max-redirects option requires a non-negative integer.";
                return result;
            }
            result.options.http.max_redirects = *parsed;
            continue;
        }

        if (current == "--no-redirects") {
            result.options.http.follow_redirects = false;
            continue;
        }

        if (current == "--insecure") {
            result.options.http.verify_peer = false;
            continue;
        }

        if (current == "--no-store-html") {
            result.options.store_html_source = false;
            continue;
        }

        if (current == "--stay-within-seeds") {
            result.options.scope.stay_within_seed_hosts = true;
            continue;
        }

        if (current == "--no-subdomains") {
            result.options.scope.allow_subdomains = false;
            continue;
        }

        if (current.starts_with("--ca-bundle")) {
            const auto value = read_value(args, index, "--ca-bundle");
            const std::string trimmed = value ? trim_copy(*value) : std::string();
            if (trimmed.empty()) {
                result.error_message = "The --ca-bundle option requires a value.";
                return result;
            }
            result.options.http.ca_bundle_path = utf8_to_path(trimmed);
            continue;
        }

        if (current.starts_with("--header")) {
            const auto value = read_value(args, index, "--header");
            if (!value) {
                result.error_message = "The --header option requires a value.";
                return result;
            }
            const auto header = read_header(*value);
            if (!header) {
                result.error_message = "The --header option must use 'Name: Value' format.";
                return result;
            }
            result.options.http.headers.push_back(*header);
            continue;
        }

        if (current.starts_with("--process-request")) {
            const auto value = read_value(args, index, "--process-request");
            const std::string trimmed = value ? trim_copy(*value) : std::string();
            if (trimmed.empty()) {
                result.error_message = "The --process-request option requires a value.";
                return result;
            }
            result.options.process_request_file = utf8_to_path(trimmed);
            continue;
        }

        if (current.starts_with("--process-result")) {
            const auto value = read_value(args, index, "--process-result");
            const std::string trimmed = value ? trim_copy(*value) : std::string();
            if (trimmed.empty()) {
                result.error_message = "The --process-result option requires a value.";
                return result;
            }
            result.options.process_result_file = utf8_to_path(trimmed);
            continue;
        }

        if (current.starts_with("--allow-hosts")) {
            const auto value = read_value(args, index, "--allow-hosts");
            if (!value) {
                result.error_message = "The --allow-hosts option requires a value.";
                return result;
            }
            result.options.scope.allowed_hosts = split_list(*value);
            continue;
        }

        if (current.starts_with("--block-hosts")) {
            const auto value = read_value(args, index, "--block-hosts");
            if (!value) {
                result.error_message = "The --block-hosts option requires a value.";
                return result;
            }
            result.options.scope.blocked_hosts = split_list(*value);
            continue;
        }

        if (current.starts_with("--url-results-blacklist")) {
            const auto value = read_value(args, index, "--url-results-blacklist");
            if (!value) {
                result.error_message = "The --url-results-blacklist option requires a value.";
                return result;
            }
            result.options.filters.url_results_blacklist = split_list(*value);
            continue;
        }

        if (current.starts_with("--url-results-whitelist")) {
            const auto value = read_value(args, index, "--url-results-whitelist");
            if (!value) {
                result.error_message = "The --url-results-whitelist option requires a value.";
                return result;
            }
            result.options.filters.url_results_whitelist = split_list(*value);
            continue;
        }

        if (current.starts_with("--url-tasks-blacklist")) {
            const auto value = read_value(args, index, "--url-tasks-blacklist");
            if (!value) {
                result.error_message = "The --url-tasks-blacklist option requires a value.";
                return result;
            }
            result.options.filters.url_tasks_blacklist = split_list(*value);
            continue;
        }

        if (current.starts_with("--url-tasks-whitelist")) {
            const auto value = read_value(args, index, "--url-tasks-whitelist");
            if (!value) {
                result.error_message = "The --url-tasks-whitelist option requires a value.";
                return result;
            }
            result.options.filters.url_tasks_whitelist = split_list(*value);
            continue;
        }

        if (current.starts_with("--content-blacklist")) {
            const auto value = read_value(args, index, "--content-blacklist");
            if (!value) {
                result.error_message = "The --content-blacklist option requires a value.";
                return result;
            }
            result.options.filters.content_blacklist = split_list(*value);
            continue;
        }

        if (current.starts_with("--content-whitelist")) {
            const auto value = read_value(args, index, "--content-whitelist");
            if (!value) {
                result.error_message = "The --content-whitelist option requires a value.";
                return result;
            }
            result.options.filters.content_whitelist = split_list(*value);
            continue;
        }

        if (is_legacy_option(current)) {
            result.options.ignored_legacy_options.push_back(current);
            if (current.find('=') == std::string::npos) {
                if ((index + 1U) < args.size() && !args[index + 1U].starts_with("--")) {
                    ++index;
                }
            }
            continue;
        }

        result.error_message = "Unknown option: " + current;
        return result;
    }

    if (!result.options.show_help &&
        !result.options.process_request_file &&
        result.options.seed_urls.empty()) {
        result.error_message = "At least one --url option is required.";
        return result;
    }

    if (result.options.worker_count == 0U) {
        const unsigned int hardware_threads = std::thread::hardware_concurrency();
        result.options.worker_count =
            std::max<std::size_t>(1U, hardware_threads == 0U ? 4U : hardware_threads);
    }

    if (result.options.http.user_agent.empty()) {
        result.options.http.user_agent = "WebSpider/2.0";
    }

    result.success = true;
    return result;
}

}  // namespace

//==============================================================================
// Function: parse_command_line
// Description:
// Converts a narrow argv vector into the normalized UTF-8 representation used
// by the shared parser implementation.
//==============================================================================
CommandLineParseResult parse_command_line(int argc, char* argv[]) {
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(argc > 1 ? argc - 1 : 0));
    for (int index = 1; index < argc; ++index) {
        args.emplace_back(argv[index]);
    }

    return parse_command_line_impl(args);
}

//==============================================================================
// Function: parse_command_line
// Description:
// Converts a wide argv vector into UTF-8 so the shared parser can process the
// same normalized representation on every platform.
//==============================================================================
CommandLineParseResult parse_command_line(int argc, wchar_t* argv[]) {
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(argc > 1 ? argc - 1 : 0));
    for (int index = 1; index < argc; ++index) {
        args.push_back(argv[index] != nullptr ? wide_to_utf8(argv[index]) : std::string());
    }

    return parse_command_line_impl(args);
}

//==============================================================================
// Function: build_help_text
// Description:
// Builds the static help text shown on parse failures and explicit help
// requests.
//==============================================================================
std::string build_help_text() {
    return
        "WebSpider CLI\n"
        "  Library-powered recursive HTTP/HTTPS crawler.\n\n"
        "Usage:\n"
        "  WebSpider --url <start-url> [--url <another-url>] [options]\n\n"
        "Core options:\n"
        "  --url <value>                    Seed URL to scan. Repeat to add more seeds.\n"
        "  --reportfile <path>              Output report path. Default: report.txt\n"
        "  --depth <number>                 Maximum recursion depth. Default: 2\n"
        "  --threads <number>               Worker thread count. Default: hardware concurrency\n"
        "  --processes <number>             Worker process count. Default: 1\n"
        "  --max-pages <number>             Maximum number of scheduled pages. Default: 256\n"
        "  --no-store-html                  Skip storing raw HTML in accepted page records\n\n"
        "HTTP options:\n"
        "  --timeout-ms <number>            Request timeout per fetch. Default: 10000\n"
        "  --user-agent <value>             Custom HTTP User-Agent string\n"
        "  --header <Name: Value>           Repeatable custom request header\n"
        "  --no-redirects                   Disable HTTP redirect following\n"
        "  --max-redirects <number>         Redirect hop limit. Default: 16\n"
        "  --ca-bundle <path>               Explicit CA bundle path\n"
        "  --insecure                       Disable TLS peer verification\n\n"
        "Scope options:\n"
        "  --allow-hosts <list>             Comma-separated host allow-list\n"
        "  --block-hosts <list>             Comma-separated host block-list\n"
        "  --stay-within-seeds              Keep crawling within seed hosts\n"
        "  --no-subdomains                  Match only exact hosts in scope rules\n\n"
        "Filter options:\n"
        "  --url-results-blacklist <list>   Comma-separated URL keywords rejected from results\n"
        "  --url-results-whitelist <list>   Comma-separated URL keywords required in results\n"
        "  --url-tasks-blacklist <list>     Comma-separated URL keywords rejected from queued tasks\n"
        "  --url-tasks-whitelist <list>     Comma-separated URL keywords required in queued tasks\n"
        "  --content-blacklist <list>       Comma-separated content keywords rejected from results\n"
        "  --content-whitelist <list>       Comma-separated content keywords required in results\n\n"
        "Compatibility:\n"
        "  Legacy WebDriver-specific options are accepted and ignored so existing scripts do not fail.\n";
}

}  // namespace webspider::support

