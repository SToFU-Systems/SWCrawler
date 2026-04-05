//==============================================================================
// File: app/processdata.cpp
// Description:
// Implements binary request/result serialization used by the optional
// multiprocess CLI frontend and merges child-process crawl results.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <algorithm>
#include <fstream>
#include <unordered_map>
#include <unordered_set>

// Project headers
#include "app/processdata.h"
#include "support/contenthash.h"
#include "support/texttools.h"

namespace webspider::app {

namespace {

constexpr std::uint32_t kRequestMagic = 0x57535251U;
constexpr std::uint32_t kResultMagic = 0x57535254U;
constexpr std::uint32_t kBinaryVersion = 1U;

//==============================================================================
// Function: write_bytes
// Description:
// Writes an exact byte range to the output stream and reports success.
//==============================================================================
bool write_bytes(std::ofstream& output, const void* data, std::size_t size) {
    output.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    return output.good();
}

//==============================================================================
// Function: read_bytes
// Description:
// Reads an exact byte range from the input stream and reports success.
//==============================================================================
bool read_bytes(std::ifstream& input, void* data, std::size_t size) {
    input.read(static_cast<char*>(data), static_cast<std::streamsize>(size));
    return input.good();
}

//==============================================================================
// Function: write_u8
// Description:
// Writes one unsigned 8-bit value into the binary stream.
//==============================================================================
bool write_u8(std::ofstream& output, std::uint8_t value) {
    return write_bytes(output, &value, sizeof(value));
}

//==============================================================================
// Function: read_u8
// Description:
// Reads one unsigned 8-bit value from the binary stream.
//==============================================================================
bool read_u8(std::ifstream& input, std::uint8_t* value) {
    return value != nullptr && read_bytes(input, value, sizeof(*value));
}

//==============================================================================
// Function: write_u32
// Description:
// Writes one unsigned 32-bit value into the binary stream.
//==============================================================================
bool write_u32(std::ofstream& output, std::uint32_t value) {
    return write_bytes(output, &value, sizeof(value));
}

//==============================================================================
// Function: read_u32
// Description:
// Reads one unsigned 32-bit value from the binary stream.
//==============================================================================
bool read_u32(std::ifstream& input, std::uint32_t* value) {
    return value != nullptr && read_bytes(input, value, sizeof(*value));
}

//==============================================================================
// Function: write_u64
// Description:
// Writes one unsigned 64-bit value into the binary stream.
//==============================================================================
bool write_u64(std::ofstream& output, std::uint64_t value) {
    return write_bytes(output, &value, sizeof(value));
}

//==============================================================================
// Function: read_u64
// Description:
// Reads one unsigned 64-bit value from the binary stream.
//==============================================================================
bool read_u64(std::ifstream& input, std::uint64_t* value) {
    return value != nullptr && read_bytes(input, value, sizeof(*value));
}

//==============================================================================
// Function: write_size
// Description:
// Serializes a size value in a fixed-width binary representation.
//==============================================================================
bool write_size(std::ofstream& output, std::size_t value) {
    return write_u64(output, static_cast<std::uint64_t>(value));
}

//==============================================================================
// Function: read_size
// Description:
// Deserializes a size value stored in the fixed-width binary representation.
//==============================================================================
bool read_size(std::ifstream& input, std::size_t* value) {
    std::uint64_t raw = 0;
    if (value == nullptr || !read_u64(input, &raw)) {
        return false;
    }

    *value = static_cast<std::size_t>(raw);
    return true;
}

//==============================================================================
// Function: write_bool
// Description:
// Serializes a boolean flag as a single byte.
//==============================================================================
bool write_bool(std::ofstream& output, bool value) {
    return write_u8(output, value ? 1U : 0U);
}

//==============================================================================
// Function: read_bool
// Description:
// Deserializes a boolean flag stored as a single byte.
//==============================================================================
bool read_bool(std::ifstream& input, bool* value) {
    std::uint8_t raw = 0;
    if (value == nullptr || !read_u8(input, &raw)) {
        return false;
    }

    *value = raw != 0U;
    return true;
}

//==============================================================================
// Function: write_string
// Description:
// Serializes a UTF-8 string with a length prefix.
//==============================================================================
bool write_string(std::ofstream& output, std::string_view text) {
    return write_size(output, text.size()) &&
        write_bytes(output, text.data(), text.size());
}

//==============================================================================
// Function: read_string
// Description:
// Deserializes a UTF-8 string stored with a length prefix.
//==============================================================================
bool read_string(std::ifstream& input, std::string* text) {
    std::size_t size = 0;
    if (text == nullptr || !read_size(input, &size)) {
        return false;
    }

    text->assign(size, '\0');
    return size == 0U || read_bytes(input, text->data(), size);
}

//==============================================================================
// Function: write_path
// Description:
// Serializes a filesystem path as a UTF-8 string.
//==============================================================================
bool write_path(std::ofstream& output, const std::filesystem::path& path) {
    return write_string(output, support::path_to_utf8(path));
}

//==============================================================================
// Function: read_path
// Description:
// Deserializes a filesystem path encoded as UTF-8 text.
//==============================================================================
bool read_path(std::ifstream& input, std::filesystem::path* path) {
    std::string text;
    if (path == nullptr || !read_string(input, &text)) {
        return false;
    }

    *path = support::utf8_to_path(text);
    return true;
}

//==============================================================================
// Function: write_string_list
// Description:
// Serializes a string vector with a count prefix.
//==============================================================================
bool write_string_list(std::ofstream& output, const std::vector<std::string>& values) {
    if (!write_size(output, values.size())) {
        return false;
    }

    for (const std::string& value : values) {
        if (!write_string(output, value)) {
            return false;
        }
    }

    return true;
}

//==============================================================================
// Function: read_string_list
// Description:
// Deserializes a string vector stored with a count prefix.
//==============================================================================
bool read_string_list(std::ifstream& input, std::vector<std::string>* values) {
    std::size_t count = 0;
    if (values == nullptr || !read_size(input, &count)) {
        return false;
    }

    values->clear();
    values->reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        std::string value;
        if (!read_string(input, &value)) {
            return false;
        }

        values->push_back(std::move(value));
    }

    return true;
}

//==============================================================================
// Function: write_headers
// Description:
// Serializes the custom HTTP header collection from a crawl request.
//==============================================================================
bool write_headers(std::ofstream& output, const std::vector<HttpHeader>& headers) {
    if (!write_size(output, headers.size())) {
        return false;
    }

    for (const HttpHeader& header : headers) {
        if (!write_string(output, header.name) || !write_string(output, header.value)) {
            return false;
        }
    }

    return true;
}

//==============================================================================
// Function: read_headers
// Description:
// Deserializes the custom HTTP header collection from a request file.
//==============================================================================
bool read_headers(std::ifstream& input, std::vector<HttpHeader>* headers) {
    std::size_t count = 0;
    if (headers == nullptr || !read_size(input, &count)) {
        return false;
    }

    headers->clear();
    headers->reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        HttpHeader header;
        if (!read_string(input, &header.name) || !read_string(input, &header.value)) {
            return false;
        }

        headers->push_back(std::move(header));
    }

    return true;
}

//==============================================================================
// Function: write_word_stats
// Description:
// Serializes the aggregate top-word statistics from a crawl result.
//==============================================================================
bool write_word_stats(std::ofstream& output, const std::vector<WordStat>& stats) {
    if (!write_size(output, stats.size())) {
        return false;
    }

    for (const WordStat& stat : stats) {
        if (!write_string(output, stat.word) || !write_size(output, stat.frequency)) {
            return false;
        }
    }

    return true;
}

//==============================================================================
// Function: read_word_stats
// Description:
// Deserializes the aggregate top-word statistics from a result file.
//==============================================================================
bool read_word_stats(std::ifstream& input, std::vector<WordStat>* stats) {
    std::size_t count = 0;
    if (stats == nullptr || !read_size(input, &count)) {
        return false;
    }

    stats->clear();
    stats->reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        WordStat stat;
        if (!read_string(input, &stat.word) || !read_size(input, &stat.frequency)) {
            return false;
        }

        stats->push_back(std::move(stat));
    }

    return true;
}

//==============================================================================
// Function: write_metrics
// Description:
// Serializes crawl metrics counters into the binary stream.
//==============================================================================
bool write_metrics(std::ofstream& output, const CrawlMetrics& metrics) {
    return write_size(output, metrics.scheduled_urls) &&
        write_size(output, metrics.completed_pages) &&
        write_size(output, metrics.failed_requests) &&
        write_size(output, metrics.duplicate_pages) &&
        write_size(output, metrics.filtered_results) &&
        write_size(output, metrics.discovered_links) &&
        write_size(output, metrics.scope_rejections) &&
        write_size(output, metrics.callback_rejections);
}

//==============================================================================
// Function: read_metrics
// Description:
// Deserializes crawl metrics counters from the binary stream.
//==============================================================================
bool read_metrics(std::ifstream& input, CrawlMetrics* metrics) {
    return metrics != nullptr &&
        read_size(input, &metrics->scheduled_urls) &&
        read_size(input, &metrics->completed_pages) &&
        read_size(input, &metrics->failed_requests) &&
        read_size(input, &metrics->duplicate_pages) &&
        read_size(input, &metrics->filtered_results) &&
        read_size(input, &metrics->discovered_links) &&
        read_size(input, &metrics->scope_rejections) &&
        read_size(input, &metrics->callback_rejections);
}

//==============================================================================
// Function: write_page
// Description:
// Serializes one accepted crawl page into the binary result stream.
//==============================================================================
bool write_page(std::ofstream& output, const CrawlPage& page) {
    return write_string(output, page.request_url) &&
        write_string(output, page.url) &&
        write_string(output, page.html_source) &&
        write_string(output, page.text_body) &&
        write_string_list(output, page.discovered_links) &&
        write_u64(output, page.time_elapsed_ms) &&
        write_size(output, page.depth);
}

//==============================================================================
// Function: read_page
// Description:
// Deserializes one accepted crawl page from the binary result stream.
//==============================================================================
bool read_page(std::ifstream& input, CrawlPage* page) {
    return page != nullptr &&
        read_string(input, &page->request_url) &&
        read_string(input, &page->url) &&
        read_string(input, &page->html_source) &&
        read_string(input, &page->text_body) &&
        read_string_list(input, &page->discovered_links) &&
        read_u64(input, &page->time_elapsed_ms) &&
        read_size(input, &page->depth);
}

//==============================================================================
// Function: write_request_payload
// Description:
// Serializes the request fields that child processes need to execute a crawl.
//==============================================================================
bool write_request_payload(std::ofstream& output, const CrawlRequest& request) {
    const bool has_ca_bundle = request.http.ca_bundle_path.has_value();

    return write_string_list(output, request.seed_urls) &&
        write_path(output, request.report_file) &&
        write_size(output, request.max_depth) &&
        write_size(output, request.worker_count) &&
        write_size(output, request.process_count) &&
        write_size(output, request.max_pages) &&
        write_bool(output, request.store_html_source) &&
        write_u32(output, request.http.timeout_ms) &&
        write_string(output, request.http.user_agent) &&
        write_bool(output, request.http.follow_redirects) &&
        write_size(output, request.http.max_redirects) &&
        write_bool(output, request.http.verify_peer) &&
        write_bool(output, request.http.accept_compression) &&
        write_bool(output, has_ca_bundle) &&
        (!has_ca_bundle || write_path(output, *request.http.ca_bundle_path)) &&
        write_headers(output, request.http.headers) &&
        write_string_list(output, request.filters.url_results_blacklist) &&
        write_string_list(output, request.filters.url_results_whitelist) &&
        write_string_list(output, request.filters.url_tasks_blacklist) &&
        write_string_list(output, request.filters.url_tasks_whitelist) &&
        write_string_list(output, request.filters.content_blacklist) &&
        write_string_list(output, request.filters.content_whitelist) &&
        write_bool(output, request.scope.stay_within_seed_hosts) &&
        write_bool(output, request.scope.allow_subdomains) &&
        write_string_list(output, request.scope.allowed_hosts) &&
        write_string_list(output, request.scope.blocked_hosts);
}

//==============================================================================
// Function: read_request_payload
// Description:
// Deserializes the request fields stored for a child process.
//==============================================================================
bool read_request_payload(std::ifstream& input, CrawlRequest* request) {
    bool has_ca_bundle = false;
    request->http.ca_bundle_path.reset();

    if (!read_string_list(input, &request->seed_urls) ||
        !read_path(input, &request->report_file) ||
        !read_size(input, &request->max_depth) ||
        !read_size(input, &request->worker_count) ||
        !read_size(input, &request->process_count) ||
        !read_size(input, &request->max_pages) ||
        !read_bool(input, &request->store_html_source) ||
        !read_u32(input, &request->http.timeout_ms) ||
        !read_string(input, &request->http.user_agent) ||
        !read_bool(input, &request->http.follow_redirects) ||
        !read_size(input, &request->http.max_redirects) ||
        !read_bool(input, &request->http.verify_peer) ||
        !read_bool(input, &request->http.accept_compression) ||
        !read_bool(input, &has_ca_bundle)) {
        return false;
    }

    if (has_ca_bundle) {
        std::filesystem::path ca_bundle_path;
        if (!read_path(input, &ca_bundle_path)) {
            return false;
        }

        request->http.ca_bundle_path = std::move(ca_bundle_path);
    }

    return read_headers(input, &request->http.headers) &&
        read_string_list(input, &request->filters.url_results_blacklist) &&
        read_string_list(input, &request->filters.url_results_whitelist) &&
        read_string_list(input, &request->filters.url_tasks_blacklist) &&
        read_string_list(input, &request->filters.url_tasks_whitelist) &&
        read_string_list(input, &request->filters.content_blacklist) &&
        read_string_list(input, &request->filters.content_whitelist) &&
        read_bool(input, &request->scope.stay_within_seed_hosts) &&
        read_bool(input, &request->scope.allow_subdomains) &&
        read_string_list(input, &request->scope.allowed_hosts) &&
        read_string_list(input, &request->scope.blocked_hosts);
}

//==============================================================================
// Function: write_result_payload
// Description:
// Serializes the full crawl result produced by one worker process.
//==============================================================================
bool write_result_payload(std::ofstream& output, const CrawlResult& result) {
    if (!write_size(output, result.pages.size())) {
        return false;
    }

    for (const CrawlPage& page : result.pages) {
        if (!write_page(output, page)) {
            return false;
        }
    }

    return write_metrics(output, result.metrics) &&
        write_word_stats(output, result.top_words) &&
        write_u64(output, result.elapsed_ms) &&
        write_bool(output, result.cancelled);
}

//==============================================================================
// Function: read_result_payload
// Description:
// Deserializes the full crawl result written by one worker process.
//==============================================================================
bool read_result_payload(std::ifstream& input, CrawlResult* result) {
    std::size_t page_count = 0;
    if (result == nullptr || !read_size(input, &page_count)) {
        return false;
    }

    result->pages.clear();
    result->pages.reserve(page_count);
    for (std::size_t index = 0; index < page_count; ++index) {
        CrawlPage page;
        if (!read_page(input, &page)) {
            return false;
        }

        result->pages.push_back(std::move(page));
    }

    return read_metrics(input, &result->metrics) &&
        read_word_stats(input, &result->top_words) &&
        read_u64(input, &result->elapsed_ms) &&
        read_bool(input, &result->cancelled);
}

//==============================================================================
// Function: write_file_header
// Description:
// Writes the shared binary header used by both request and result files.
//==============================================================================
bool write_file_header(std::ofstream& output, std::uint32_t magic) {
    return write_u32(output, magic) && write_u32(output, kBinaryVersion);
}

//==============================================================================
// Function: read_file_header
// Description:
// Reads and validates the shared binary header for request and result files.
//==============================================================================
bool read_file_header(std::ifstream& input, std::uint32_t expected_magic) {
    std::uint32_t actual_magic = 0;
    std::uint32_t version = 0;
    return read_u32(input, &actual_magic) &&
        read_u32(input, &version) &&
        actual_magic == expected_magic &&
        version == kBinaryVersion;
}

//==============================================================================
// Function: build_top_words
// Description:
// Recomputes the top-word statistics from a deduplicated page list.
//==============================================================================
std::vector<WordStat> build_top_words(const std::vector<CrawlPage>& pages) {
    std::unordered_map<std::string, std::size_t> frequencies;

    for (const CrawlPage& page : pages) {
        for (const std::string& word : support::tokenize_words(page.text_body)) {
            if (word.size() < 3U) {
                continue;
            }

            ++frequencies[word];
        }
    }

    std::vector<WordStat> result;
    result.reserve(frequencies.size());
    for (const auto& [word, frequency] : frequencies) {
        result.push_back(WordStat{word, frequency});
    }

    std::sort(result.begin(), result.end(), [](const WordStat& left, const WordStat& right) {
        if (left.frequency != right.frequency) {
            return left.frequency > right.frequency;
        }

        return left.word < right.word;
    });

    if (result.size() > 50U) {
        result.resize(50U);
    }

    return result;
}

}  // namespace

//==============================================================================
// Function: write_request_data
// Description:
// Serializes a crawl request into a binary file for a child worker process.
//==============================================================================
bool write_request_data(const std::filesystem::path& file_path, const CrawlRequest& request) {
    std::ofstream output(file_path, std::ios::binary | std::ios::trunc);
    return output.is_open() &&
        write_file_header(output, kRequestMagic) &&
        write_request_payload(output, request) &&
        output.good();
}

//==============================================================================
// Function: read_request_data
// Description:
// Deserializes a crawl request previously written for a child worker process.
//==============================================================================
bool read_request_data(const std::filesystem::path& file_path, CrawlRequest* request) {
    std::ifstream input(file_path, std::ios::binary);
    if (request == nullptr || !input.is_open() || !read_file_header(input, kRequestMagic)) {
        return false;
    }

    CrawlRequest loaded_request;
    if (!read_request_payload(input, &loaded_request)) {
        return false;
    }

    *request = std::move(loaded_request);
    return true;
}

//==============================================================================
// Function: write_result_data
// Description:
// Serializes a crawl result into a binary file produced by a child worker.
//==============================================================================
bool write_result_data(const std::filesystem::path& file_path, const CrawlResult& result) {
    std::ofstream output(file_path, std::ios::binary | std::ios::trunc);
    return output.is_open() &&
        write_file_header(output, kResultMagic) &&
        write_result_payload(output, result) &&
        output.good();
}

//==============================================================================
// Function: read_result_data
// Description:
// Deserializes a crawl result written by a child worker process.
//==============================================================================
bool read_result_data(const std::filesystem::path& file_path, CrawlResult* result) {
    std::ifstream input(file_path, std::ios::binary);
    if (result == nullptr || !input.is_open() || !read_file_header(input, kResultMagic)) {
        return false;
    }

    CrawlResult loaded_result;
    if (!read_result_payload(input, &loaded_result)) {
        return false;
    }

    *result = std::move(loaded_result);
    return true;
}

//==============================================================================
// Function: merge_results
// Description:
// Merges multiple child-process crawl results into one deduplicated final
// result and rebuilds the aggregate top-word statistics.
//==============================================================================
CrawlResult merge_results(const std::vector<CrawlResult>& parts, std::uint64_t elapsed_ms) {
    CrawlResult merged;
    merged.elapsed_ms = elapsed_ms;

    std::unordered_map<std::string, CrawlPage> pages_by_url;
    std::unordered_set<std::uint64_t> page_hashes;

    for (const CrawlResult& part : parts) {
        merged.metrics.scheduled_urls += part.metrics.scheduled_urls;
        merged.metrics.failed_requests += part.metrics.failed_requests;
        merged.metrics.duplicate_pages += part.metrics.duplicate_pages;
        merged.metrics.filtered_results += part.metrics.filtered_results;
        merged.metrics.discovered_links += part.metrics.discovered_links;
        merged.metrics.scope_rejections += part.metrics.scope_rejections;
        merged.metrics.callback_rejections += part.metrics.callback_rejections;
        merged.cancelled = merged.cancelled || part.cancelled;

        for (const CrawlPage& page : part.pages) {
            if (pages_by_url.contains(page.url)) {
                ++merged.metrics.duplicate_pages;
                continue;
            }

            const std::uint64_t page_hash = support::fnv1a64(page.text_body);
            if (!page_hashes.insert(page_hash).second) {
                ++merged.metrics.duplicate_pages;
                continue;
            }

            pages_by_url.emplace(page.url, page);
        }
    }

    merged.pages.reserve(pages_by_url.size());
    for (auto& [url, page] : pages_by_url) {
        (void)url;
        merged.pages.push_back(std::move(page));
    }

    std::sort(merged.pages.begin(), merged.pages.end(), [](const CrawlPage& left, const CrawlPage& right) {
        return left.url < right.url;
    });

    merged.metrics.completed_pages = merged.pages.size();
    merged.top_words = build_top_words(merged.pages);
    return merged;
}

}  // namespace webspider::app
