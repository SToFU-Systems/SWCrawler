# WebSpider SDK Specification

## What This Document Is

This document is the detailed human-oriented specification of the WebSpider SDK.

It is written for:

- developers who want to embed the crawler into a native C++ application
- teams who want to call the crawler from Python, Java, Rust, Go, or another language
- integrators who need to understand the package layout, binary artifacts, configuration model, output formats, and limits of the current implementation
- architects who need to decide where WebSpider fits in a larger indexing, auditing, ETL, or analysis pipeline

The goal of this document is simple: after reading it, a developer should understand what WebSpider is, what it is not, how it behaves, how to configure it, what it returns, how to export results, and how to integrate it safely.

## Product Summary

WebSpider is a lightweight crawling SDK written in C++20.

At a high level, it:

- starts from one or more seed URLs
- downloads HTML pages over HTTP or HTTPS
- extracts normalized links
- converts HTML into plain text
- filters URLs and content
- recursively schedules more URLs
- deduplicates URLs and page content
- returns structured results
- exports those results as text, JSON, or CSV

WebSpider is intended to be embedded into real software, not only run as a standalone executable.

The repository currently ships four usage layers:

1. Native C++ API
2. Stable C ABI for FFI and foreign-language integration
3. Build artifacts and public headers
4. CLI example application built on top of the library

## What WebSpider Is Good For

WebSpider is a good fit for:

- content audits
- SEO discovery and crawl prototyping
- documentation and knowledge-base scans
- migration preparation
- internal site inventories
- compliance or policy keyword scans
- automation pipelines that need structured crawl results
- service backends that expose crawling to other systems

## What WebSpider Is Not

WebSpider is intentionally not a browser engine.

Today it does not try to be:

- a headless browser
- a JavaScript renderer
- a DOM automation tool
- a Selenium replacement
- a robots.txt policy engine
- a full distributed crawling cluster

This matters. WebSpider is optimized for lightweight HTTP fetching and static HTML analysis, not for executing JavaScript-heavy pages.

## Current Version And Compatibility Markers

Current SDK identity:

- semantic version: `1.0.0`
- SDK generation: `1`

Runtime and compile-time version inspection is available through:

- [versionapi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\versionapi.h)
- [capi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\capi.h)

Use these markers when:

- validating a packaged binary at runtime
- checking compatibility in a binding layer
- generating diagnostics for support or CI

## Delivery Model

WebSpider is delivered in two binary forms:

- static library for native embedding
- shared library for C ABI and foreign-language integration

It is also delivered with two header entry styles:

- full header tree under `include/webspider`
- build outputs under `artifacts/<Configuration>`

### Build Artifact Layout

### Binary Layout By Platform

Windows:

- static library: `artifacts/<Configuration>/lib/webspider.lib`
- shared FFI library: `artifacts/<Configuration>/webspider_ffi.dll`
- import library: `artifacts/<Configuration>/lib/webspider_ffi.lib`

Linux package layout:

- `artifacts/<Configuration>/lib/libwebspider.a`
- `artifacts/<Configuration>/libwebspider_ffi.so`

macOS package layout:

- `artifacts/<Configuration>/lib/libwebspider.a`
- `artifacts/<Configuration>/libwebspider_ffi.dylib`

## High-Level Runtime Model

The internal crawl model is simple:

1. Normalize the seed URLs
2. Place accepted seeds into the pending queue
3. Run worker threads
4. Fetch one page per task
5. Normalize the effective URL
6. Reject out-of-scope or filtered URLs
7. Convert HTML to text
8. Deduplicate by content hash
9. Extract links
10. Decide whether discovered links should be queued
11. Decide whether the processed page should remain in the result set
12. Store the accepted page
13. Aggregate metrics and top words
14. Export the result in the format the caller needs

This is the conceptual path. Different integration layers expose different parts of this flow.

## Runtime Layers

### 1. Native C++ Layer

This is the richest typed API.

Main headers:

- [webspider.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\webspider.h)
- [crawlmodels.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\crawlmodels.h)
- [crawlapi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\crawlapi.h)
- [reportapi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\reportapi.h)
- [urltools.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\urltools.h)
- [htmltools.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\htmltools.h)
- [versionapi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\versionapi.h)

Use this layer when:

- your application is already native C++
- you want typed request and result models
- you want callback-based progress and filtering
- you want the least impedance between your code and the crawler core

### 2. Stable C ABI Layer

This is the language-neutral FFI layer.

Header:

- [capi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\capi.h)

Implementation:

- [capi.cpp](Q:\Projects\SToFU\Web\WebSpider\src\api\capi.cpp)

Use this layer when:

- you need to call WebSpider from Python
- you need JVM interop through JNA or JNI wrappers
- you need Rust FFI
- you need Go cgo
- you need a stable non-templated ABI boundary

This layer intentionally exposes:

- request creation and configuration
- request validation
- synchronous crawl execution
- metrics access
- page access
- JSON export
- text/JSON/CSV file export
- version discovery

This layer intentionally does not currently expose:

- callback bridge
- async job handle
- built-in event streaming

### 3. CLI Layer

The CLI is an example application, not the only supported product surface.

Main entry:

- [appmain.cpp](Q:\Projects\SToFU\Web\WebSpider\src\app\appmain.cpp)

Use the CLI when:

- you need a quick crawl from a terminal
- you need smoke testing in CI
- you need the current multiprocess orchestration path

Important current detail:

- `worker_count` is used inside the core crawl engine
- `process_count` is currently honored by the CLI-oriented multiprocess runner
- direct native library calls like `webspider::crawl_now(...)`
- and direct C ABI calls like `ws_crawl(...)`
  currently run in-process and do not automatically spawn child processes

That distinction is important for correct integration planning.

## Detailed Native C++ Request Model

The full request type is:

- [CrawlRequest](Q:\Projects\SToFU\Web\WebSpider\include\webspider\crawlmodels.h)

### `seed_urls`

Meaning:

- start points of the crawl

Behavior:

- each URL is normalized
- invalid or unsupported URLs are ignored during normalization
- duplicates collapse into one logical task

Recommendation:

- always pass at least one valid `http://` or `https://` URL

### `report_file`

Meaning:

- default destination used by the text-report convenience call

Typical value:

- `"report.txt"`

### `max_depth`

Meaning:

- maximum recursive distance from the seeds

Interpretation:

- `0` means only the seed pages themselves
- `1` means seeds plus links discovered on the seeds
- `2` means one layer deeper, and so on

Recommendation:

- start with `1` or `2` for most production usage

### `worker_count`

Meaning:

- number of worker threads inside one process

Behavior:

- `0` means the library chooses a hardware-based default

Recommendation:

- small sites: `2` to `4`
- medium sites: `4` to `8`
- heavier workloads: test based on CPU, I/O latency, and remote site behavior

### `process_count`

Meaning:

- number of worker processes requested by the caller

Current effective behavior:

- actively used by the CLI multiprocess runner
- stored in request models and exports
- not automatically used by direct in-process C++ or C ABI crawl calls

Recommendation:

- if you need real multiprocess behavior today, use the packaged CLI or embed the CLI runner behavior into your own orchestration layer

### `max_pages`

Meaning:

- maximum number of scheduled pages allowed for the crawl

This is one of the most important safety limits in the SDK.

### `store_html_source`

Meaning:

- whether to keep raw HTML inside each accepted page

Tradeoff:

- `true` gives richer post-processing
- `false` saves memory and reduces output size

### `http`

Type:

- `HttpOptions`

Fields:

- `timeout_ms`
  request timeout
- `user_agent`
  outbound User-Agent string
- `follow_redirects`
  whether HTTP redirects are followed
- `max_redirects`
  redirect hop limit
- `verify_peer`
  TLS certificate verification
- `accept_compression`
  whether compressed responses are accepted
- `ca_bundle_path`
  optional custom CA bundle
- `headers`
  additional outbound headers

Use this block when:

- the target site requires a custom identity
- you need a short timeout for batch pipelines
- you need a custom CA bundle in controlled environments

### `scope`

Type:

- `CrawlScope`

Fields:

- `stay_within_seed_hosts`
  restrict crawl to the seed host set
- `allow_subdomains`
  allow or reject subdomain matches in scope checks
- `allowed_hosts`
  explicit allow-list
- `blocked_hosts`
  explicit block-list

Typical use:

- `stay_within_seed_hosts = true` for safety on most site-local crawls

### `filters`

Type:

- `CrawlFilters`

Available lists:

- `url_results_blacklist`
- `url_results_whitelist`
- `url_tasks_blacklist`
- `url_tasks_whitelist`
- `content_blacklist`
- `content_whitelist`

Mental model:

- task filters decide what may be queued
- result filters decide what may stay in the final result

## Detailed Native C++ Result Model

The full result type is:

- [CrawlResult](Q:\Projects\SToFU\Web\WebSpider\include\webspider\crawlmodels.h)

### `pages`

Accepted pages after filtering, deduplication, and callbacks.

Each [CrawlPage](Q:\Projects\SToFU\Web\WebSpider\include\webspider\crawlmodels.h) contains:

- `request_url`
  the URL originally requested by the task
- `url`
  the normalized effective final URL
- `html_source`
  raw HTML if stored
- `text_body`
  extracted plain text
- `discovered_links`
  normalized discovered outgoing links
- `time_elapsed_ms`
  processing time for this page
- `depth`
  crawl depth of this page

### `metrics`

Aggregate crawl counters:

- `scheduled_urls`
- `completed_pages`
- `failed_requests`
- `duplicate_pages`
- `filtered_results`
- `discovered_links`
- `scope_rejections`
- `callback_rejections`

### `top_words`

Top word frequencies derived from accepted page text.

### `elapsed_ms`

Total crawl wall-clock time.

### `cancelled`

Whether the crawl ended in a cancelled state.

## Native C++ Usage Examples

### Minimal Example

```cpp
#include <webspider/webspider.h>

int main() {
    webspider::CrawlRequest request = webspider::make_request("https://example.com");
    request.max_depth = 1;
    request.worker_count = 4;
    request.max_pages = 32;
    request.scope.stay_within_seed_hosts = true;

    const webspider::CrawlResult result = webspider::crawl_now(request);
    webspider::write_text_report("example-report.txt", request, result);
    webspider::write_json_report("example-report.json", request, result);
    webspider::write_csv_report("example-report.csv", result);
    return 0;
}
```

### More Controlled Example

```cpp
#include <iostream>
#include <webspider/webspider.h>

int main() {
    webspider::CrawlRequest request;
    request.seed_urls = {
        "https://example.com",
        "https://example.org"
    };
    request.max_depth = 2;
    request.worker_count = 6;
    request.max_pages = 128;
    request.store_html_source = false;
    request.scope.stay_within_seed_hosts = true;
    request.scope.allow_subdomains = false;
    request.filters.url_tasks_blacklist = {"logout", "cart", "signin"};
    request.filters.content_blacklist = {"temporarily unavailable"};
    request.http.timeout_ms = 8000;
    request.http.user_agent = "MyAuditBot/1.0";

    webspider::CrawlCallbacks callbacks;
    callbacks.on_task_started = [](const webspider::CrawlProgress& progress) {
        std::cout << "Scanning: " << progress.url << "\n";
    };
    callbacks.on_error = [](const webspider::CrawlError& error) {
        std::cout << "Error: " << error.url << " -> " << error.message << "\n";
    };
    callbacks.should_queue_url = [](std::string_view url, std::size_t depth) {
        return depth < 3 && url.find("private") == std::string_view::npos;
    };

    webspider::Crawler crawler(callbacks);
    const webspider::CrawlResult result = crawler.crawl(request);
    std::cout << "Accepted pages: " << result.metrics.completed_pages << "\n";
    return 0;
}
```

## Handlers, Callbacks, And Decision Points

WebSpider currently has three important decision layers:

1. built-in scope and filter rules
2. source-level handlers in the project tree
3. optional public C++ callbacks

### Source Handlers

Files:

- [urlhandler.cpp](Q:\Projects\SToFU\Web\WebSpider\src\handlers\urlhandler.cpp)
- [pagehandler.cpp](Q:\Projects\SToFU\Web\WebSpider\src\handlers\pagehandler.cpp)

Meaning:

- URL handler decides whether a discovered URL should be queued
- page handler decides whether a processed page should remain in the final result

Contract:

- `true` means accept
- `false` means reject

Threading note:

- these handlers are called inside a multithreaded crawl context
- if you add shared mutable state there, you must synchronize it explicitly

Process note:

- if you use CLI multiprocess mode, each process has its own in-memory handler state
- shared cross-process state is not provided automatically

### Public C++ Callbacks

Exposed through [crawlapi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\crawlapi.h):

- `on_task_started`
- `on_page_accepted`
- `on_error`
- `should_queue_url`
- `should_keep_page`

These are useful when:

- you want runtime feedback
- you want app-specific veto rules
- you want to attach logging or progress UI

## CLI And Multiprocess Orchestration

The CLI parser lives in:

- [cliparser.cpp](Q:\Projects\SToFU\Web\WebSpider\src\support\cliparser.cpp)

Important switches:

- `--url <value>`
- `--reportfile <path>`
- `--depth <number>`
- `--threads <number>`
- `--processes <number>`
- `--max-pages <number>`
- `--timeout-ms <number>`
- `--stay-within-seeds`
- `--allow-hosts <list>`
- `--block-hosts <list>`
- `--header <Name: Value>`
- `--user-agent <value>`
- `--no-redirects`
- `--max-redirects <number>`
- `--ca-bundle <path>`
- `--insecure`

### Current Multiprocess Behavior

The multiprocess runner lives in:

- [processrun.cpp](Q:\Projects\SToFU\Web\WebSpider\src\app\processrun.cpp)

Current behavior:

- the parent process normalizes seed URLs
- seeds are split into shards
- child processes receive binary request files
- child processes run normal in-process crawls
- the parent merges all child results

Important limitation:

- if there is only one valid seed after normalization, the current runner falls back to single-process execution

### CLI Example

```powershell
out\Release\WebSpider.exe `
  --url https://example.com `
  --url https://example.org `
  --depth 1 `
  --threads 4 `
  --processes 2 `
  --max-pages 64 `
  --stay-within-seeds `
  --reportfile out\report.txt
```

## Export Specification

Exports are implemented in:

- [reportapi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\reportapi.h)
- [crawlreport.cpp](Q:\Projects\SToFU\Web\WebSpider\src\core\crawlreport.cpp)

### Text Report

Purpose:

- operator-readable summary

Contains:

- library version
- request summary
- limits
- scope
- metrics
- top words
- page summaries

### Request JSON

Use:

- debugging configuration
- serializing crawl intent
- integrations that want to inspect settings before execution

API:

- `build_request_json`
- `write_request_json`

### Result JSON

Use:

- structured result processing
- language bindings
- message queues
- post-processing pipelines

API:

- `build_result_json`
- `write_result_json`

### Combined JSON Report

Use:

- preserving the full story of a crawl in one document

Contains:

- library metadata
- request block
- result block

API:

- `build_json_report`
- `write_json_report`

Example top-level shape:

```json
{
  "library": {
    "name": "WebSpider",
    "version": "1.0.0",
    "api_generation": 1
  },
  "request": {
    "seed_urls": ["https://example.com"]
  },
  "result": {
    "elapsed_ms": 241,
    "metrics": {
      "completed_pages": 1
    },
    "pages": []
  }
}
```

### CSV Export

Purpose:

- spreadsheet and BI compatibility

Current columns:

- `url`
- `request_url`
- `depth`
- `elapsed_ms`
- `discovered_links`
- `text_body`

API:

- `write_csv_report`

## Stable C ABI Specification

Header:

- [capi.h](Q:\Projects\SToFU\Web\WebSpider\include\webspider\capi.h)

Shared library:

- Windows: `artifacts/<Configuration>/webspider_ffi.dll`

### ABI Model

The ABI is handle-based.

Opaque handles:

- `ws_request_t`
- `ws_result_t`

This design avoids exposing C++ STL types over the ABI boundary.

### Memory Ownership Rules

Rules you must follow:

- create request handles with `ws_request_create`
- destroy them with `ws_request_destroy`
- result handles returned by `ws_crawl` must be destroyed with `ws_result_destroy`
- strings returned by functions such as `ws_result_to_json` must be freed with `ws_string_free`

If you violate these rules, leaks are your responsibility.

### Request Lifecycle

Typical sequence:

1. `ws_request_create`
2. configure request fields
3. optionally `ws_request_validate`
4. `ws_crawl`
5. inspect result or export it
6. destroy handles

### What The C ABI Exposes

Request setup:

- seed URLs
- report file
- depth
- worker count
- process count
- max pages
- HTML storage flag
- timeout
- user-agent
- redirects
- TLS verification
- compression
- CA bundle
- headers
- scope
- filter lists

Result access:

- page count
- elapsed time
- cancellation flag
- metrics
- page URL
- page request URL
- page text
- page HTML
- page depth
- page elapsed time
- page links as JSON
- full result as JSON
- text, JSON, CSV file export

### Important Current C ABI Limitation

`ws_crawl` currently executes an in-process crawl.

That means:

- `worker_count` affects real execution
- `process_count` is stored in the request model and exports
- but `process_count` is not currently used by `ws_crawl` to spawn child processes

If you need true multiprocess behavior from another language today, the current recommended path is:

- orchestrate multiple CLI runs
- or build your own process orchestration around the shared library

### Minimal C ABI Example

```cpp
#include "webspiderc.h"

int main() {
    ws_request_t* request = ws_request_create();
    ws_request_add_seed_url(request, "https://example.com");
    ws_request_set_worker_count(request, 4);
    ws_request_set_max_depth(request, 1);
    ws_request_set_max_pages(request, 16);
    ws_request_set_stay_within_seed_hosts(request, 1);

    ws_result_t* result = ws_crawl(request, nullptr);
    ws_request_destroy(request);
    if (result == nullptr) {
        return 1;
    }

    ws_result_write_json_report(result, "ffi-report.json");
    ws_result_destroy(result);
    return 0;
}
```

## Language Integration Guide

Bindings and examples live in:

- [bindings](Q:\Projects\SToFU\Web\WebSpider\bindings)

### Python

Files:

- [webspider.py](Q:\Projects\SToFU\Web\WebSpider\bindings\python\webspider.py)
- [example.py](Q:\Projects\SToFU\Web\WebSpider\bindings\python\example.py)

Use Python when:

- you need scripting
- you want notebook-based data exploration
- you need simple automation without writing C++

Current wrapper style:

- `ctypes`

Good for:

- zero-compile quick integration

### Java

File:

- [webspiderjnaexample.java](Q:\Projects\SToFU\Web\WebSpider\bindings\java\webspiderjnaexample.java)

Use Java when:

- your platform already runs on the JVM
- you want to call the SDK from backend services or enterprise tooling

Current wrapper style:

- JNA

### Rust

Files:

- [Cargo.toml](Q:\Projects\SToFU\Web\WebSpider\bindings\rust\Cargo.toml)
- [main.rs](Q:\Projects\SToFU\Web\WebSpider\bindings\rust\src\main.rs)

Use Rust when:

- you want a safer systems wrapper
- you want to build a Rust-native higher-level crate on top of the stable ABI

### Go

File:

- [main.go](Q:\Projects\SToFU\Web\WebSpider\bindings\go\main.go)

Use Go when:

- you want service integration
- you want workers around the crawl engine
- you want cgo access to the built shared library

## Build Specification

The build driver is:

- [buildproject.py](Q:\Projects\SToFU\Web\WebSpider\scripts\buildproject.py)

### Windows

```powershell
py -3 scripts/buildproject.py --configuration Debug
py -3 scripts/buildproject.py --configuration Release
```

Build output:

- CLI executable
- static library
- shared FFI library
- updated files under `artifacts/<Configuration>`

### Linux

```bash
python3 scripts/buildproject.py --configuration Debug
python3 scripts/buildproject.py --configuration Release
```

### macOS

```bash
CXX=clang++ python3 scripts/buildproject.py --configuration Debug
CXX=clang++ python3 scripts/buildproject.py --configuration Release
```

## Unicode, Paths, And Text Encoding

Current rules:

- source and documentation files are stored as UTF-8 BOM in this repository
- text exports are written as UTF-8 BOM
- CLI path handling is Unicode-aware
- JSON exports are UTF-8 text
- CSV exports are UTF-8 BOM text

This matters for:

- non-English URLs
- non-Latin text in page content
- Windows path handling

## Error Handling Model

Native C++:

- validation failures are exposed through `validate_request`
- `Crawler::crawl` may throw on invalid usage

C ABI:

- many functions return `1` for success and `0` for failure
- detailed request validation or crawl errors can be returned as UTF-8 strings
- caller must free returned error strings with `ws_string_free`

CLI:

- writes human-readable diagnostics to the console
- returns non-zero exit codes on failure

## Performance Model And Tuning

### Threads

Use `worker_count` to scale concurrent fetching inside one process.

Increase it when:

- you are network-bound
- the target site tolerates concurrency
- your host has enough CPU and memory

Reduce it when:

- remote sites rate-limit aggressively
- you are memory-constrained
- you need more predictable crawl pressure

### Processes

Use `process_count` when you run through the CLI multiprocess path.

This is useful when:

- you want stronger workload isolation
- you want to partition many seed URLs
- you want separate process address spaces

### HTML Storage

Set `store_html_source = false` when:

- you do not need raw markup later
- you want lower memory use
- you want smaller JSON outputs

### Page Budget

Always set a realistic `max_pages`.

This is the simplest safety control against:

- unexpectedly huge sites
- runaway recursion
- expensive batch jobs

## Practical Scenarios

### Scenario 1: Content Audit

Goal:

- crawl a documentation site
- stay on the same host
- export JSON for later analysis

Suggested setup:

- `stay_within_seed_hosts = true`
- `max_depth = 2`
- `store_html_source = false`
- `write_json_report(...)`

### Scenario 2: SEO Discovery Prototype

Goal:

- crawl a small site section
- inspect discovered links
- export CSV to analysts

Suggested setup:

- `max_depth = 1`
- `write_csv_report(...)`

### Scenario 3: Multi-Language Service Backend

Goal:

- use the crawler from Python or Java

Suggested setup:

- build `webspider_ffi`
- load `include/webspider/capi.h`
- use request handles and JSON result export

### Scenario 4: Controlled Batch Scan

Goal:

- scan many seeds with stronger isolation

Suggested setup:

- use the CLI with `--processes`
- shard seeds across child processes
- collect merged result exports

## Current Supported And Unsupported Features

Supported today:

- HTTP and HTTPS crawling
- recursive link discovery
- thread-based concurrency
- CLI-oriented multiprocess orchestration
- Unicode-aware path handling
- content hashing and deduplication
- scope filters
- keyword filters
- text, JSON, CSV exports
- stable C ABI
- cross-platform build outputs

Not supported today:

- JavaScript rendering
- browser automation
- robots.txt processing
- distributed cluster scheduling
- callback bridge through the C ABI
- built-in multiprocess execution inside direct `ws_crawl` or `crawl_now` calls

## Integration Checklist

Before integrating WebSpider into a real product, confirm:

1. You chose the correct API layer: C++, C ABI, or CLI
2. You set realistic `max_depth` and `max_pages`
3. You decided whether raw HTML must be stored
4. You decided whether seed-host restriction is required
5. You configured timeouts and TLS behavior appropriately
6. You decided whether thread-only or CLI multiprocess execution is needed
7. You selected the correct export format: text, JSON, or CSV
8. You checked version markers if loading shared libraries dynamically

## Where To Continue

High-level overview:

- [README.md](Q:\Projects\SToFU\Web\WebSpider\README.md)

SDK overview:

- [sdkusage.md](Q:\Projects\SToFU\Web\WebSpider\docs\sdkusage.md)

Language binding notes:

- [languagebindings.md](Q:\Projects\SToFU\Web\WebSpider\docs\languagebindings.md)
