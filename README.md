# WebSpider

WebSpider is a fast C++20 crawling SDK for teams that need to scan websites, extract readable content, follow links recursively, export structured results, and integrate crawling into native or multi-language products without dragging in a browser engine.

In practical terms, WebSpider gives you a reusable multithreaded native library, a stable C ABI for foreign-language integration, packaged binaries, and a thin CLI example. You can point it at one or more seed URLs, restrict the crawl scope, attach filters and callbacks, collect normalized pages and links, and export text, JSON, or CSV output. It is a strong fit for content audits, SEO tooling, internal knowledge-base inspection, migration discovery, QA scans, ETL pipelines, and custom site-analysis platforms.

## Start Here

If you are new to the project, use this reading order:

- `README.md`
  Product overview, build entry points, package layout, and quick-start examples.
- `docs/sdkspecification.md`
  Full human-readable SDK specification with behavior, contracts, limitations, and scenarios.
- `docs/sdkusage.md`
  Shorter SDK usage guide focused on versioning, packaging, exports, and binaries.
- `docs/languagebindings.md`
  Cross-language integration guide for Python, Java, Rust, and Go.

If you already know what you need:

- native C++ embedding: `include/webspider/webspider.h`
- language bindings and FFI: `include/webspider/capi.h`
- built binaries and libraries: `artifacts/<Configuration>/`
- runnable examples: `bindings/`

## SDK v1 At A Glance

Current SDK release identity:

- SDK generation: `1`
- semantic version: `1.0.0`
- primary native API: C++20
- stable foreign-language bridge: C ABI through `webspider_ffi`
- primary export formats: text, JSON, CSV

Current integration targets:

- native C++
- Python
- Java
- Rust
- Go

## Why Use It

- crawl real HTTP and HTTPS sites with a lightweight native runtime
- build your own tooling on top of a clean public C++ API instead of a monolithic executable
- process pages in parallel with thread-safe scheduling and deduplication
- extract plain text and normalized links without a browser dependency
- control crawl scope, filters, headers, user-agent, redirects, TLS verification, and callbacks
- export request and result data as text, JSON, or CSV
- integrate the crawler into Python, Java, Rust, Go, and other languages through a stable C ABI
- keep a simple CLI available for quick ad-hoc runs and smoke testing

## Core Capabilities

- reusable library target with public headers under `include/webspider`
- multithreaded crawl execution with `std::jthread`
- recursive crawling from one or many seed URLs
- host allow-list, block-list, seed-host scoping, and subdomain control
- keyword filters for queued URLs, accepted URLs, and accepted page content
- custom HTTP headers, custom user-agent, redirect control, timeout control, CA bundle override, and optional relaxed TLS verification
- progress callbacks, accepted-page callbacks, error callbacks, and user-defined veto hooks
- HTML-to-text conversion and link extraction helpers exposed as public API
- text, JSON, and CSV export helpers for crawl sessions
- stable C ABI for packaged shared-library usage
- consistent build artifact layout for Windows, Linux, and macOS

## Choose Your Integration Path

Use the native C++ API when:

- your application is already C++
- you want typed request and result models
- you want direct callback access

Use the C ABI when:

- you need Python, Java, Rust, Go, or another FFI-capable language
- you want a stable ABI boundary
- you want to ship a shared-library SDK to other teams

Use the CLI when:

- you need a quick terminal crawl
- you want smoke tests in CI
- you want the current built-in multiprocess orchestration path

## What The Library Returns

The public API exposes structured crawl results:

- normalized accepted pages
- original request URL and final resolved URL
- extracted plain-text body
- discovered links
- per-page elapsed time and depth
- aggregate crawl metrics
- top word statistics
- cancellation state

## Public API Surface

Main public headers:

- `include/webspider/webspider.h`
- `include/webspider/crawlmodels.h`
- `include/webspider/crawlapi.h`
- `include/webspider/reportapi.h`
- `include/webspider/htmltools.h`
- `include/webspider/urltools.h`
- `include/webspider/versionapi.h`
- `include/webspider/capi.h`

Main public entry points:

- `webspider::make_request`
- `webspider::validate_request`
- `webspider::crawl_now`
- `webspider::Crawler`
- `webspider::write_text_report`
- `webspider::write_json_report`
- `webspider::write_csv_report`
- `webspider::build_request_json`
- `webspider::build_result_json`
- `webspider::build_json_report`
- `webspider::extract_links`
- `webspider::html_to_text`
- `webspider::normalize_url`
- `webspider::resolve_url`
- `webspider::version_string`

C ABI entry points are exposed through `include/webspider/capi.h` and the
shared `webspider_ffi` library.

## Configuration Model

The request model lets you control:

- one or many seed URLs
- recursion depth
- worker thread count
- process count
- page budget
- report output path
- raw HTML storage
- request timeout
- headers and user-agent
- redirects
- TLS verification and custom CA bundle
- host allow-list and block-list
- seed-host scoping
- subdomain policy
- URL and content whitelist or blacklist filters

The result model gives you:

- accepted pages
- normalized final URLs
- original request URLs
- plain-text body content
- raw HTML when enabled
- discovered links
- page depth and page processing time
- aggregate metrics
- top-word statistics
- cancellation state

## Build

Dependencies:

- VS Code
- Python 3
- C++20 compiler
- `libcurl`

Optional runtime dependencies depend on how your local `libcurl` was built. On the verified Windows machine, the static package uses:

- `OpenSSL`
- `zlib`

### VS Code Workflow

The repository is now intentionally VS Code-only. Open the folder and use the built-in tasks:

```text
Build Debug
Build Release
Clean Output
Run Example Crawl
```

The tasks call one cross-platform build driver:

```text
scripts/buildproject.py
```

Direct terminal usage is simple too.

Windows:

```powershell
py -3 scripts/buildproject.py --configuration Debug
py -3 scripts/buildproject.py --configuration Release
```

Linux:

```bash
python3 scripts/buildproject.py --configuration Debug
python3 scripts/buildproject.py --configuration Release
```

The build driver uses:

- `MSVC` through `vcvars64.bat` on Windows
- `c++`, `ar`, and `pkg-config` on Linux and macOS

The sample CLI executable is written to:

- `artifacts/Debug/WebSpider.exe`
- `artifacts/Release/WebSpider.exe`
- `artifacts/Debug/WebSpider`
- `artifacts/Release/WebSpider`

The generated static library is written to:

- `artifacts/Debug/lib/webspider.lib`
- `artifacts/Release/lib/webspider.lib`
- `artifacts/Debug/lib/libwebspider.a`
- `artifacts/Release/lib/libwebspider.a`

The generated shared FFI library is written to:

- `artifacts/Debug/webspider_ffi.dll`
- `artifacts/Release/webspider_ffi.dll`
- `artifacts/Debug/libwebspider_ffi.so`
- `artifacts/Release/libwebspider_ffi.so`
- `artifacts/Debug/libwebspider_ffi.dylib`
- `artifacts/Release/libwebspider_ffi.dylib`

Each successful build refreshes only the active `artifacts/<Configuration>/`
tree for the current host platform.

### Build As A Library

WebSpider remains library-first even without a project generator. To consume it manually:

- add `include/` to your include paths
- link the generated static library from `artifacts/<Configuration>/lib`
- link `libcurl` and the platform dependencies required by your local toolchain
- use the shared `webspider_ffi` library when integrating through the stable C ABI

### Use The Built Artifacts

For local consumption and redistribution, use the supported repository layout:

- include `include/webspider/webspider.h` for C++
- include `include/webspider/capi.h` for C, Python, Java, Rust, Go, and other FFI consumers
- link the library from `artifacts/<Configuration>/lib`
- load the shared FFI library from `artifacts/<Configuration>`
- keep linking the platform `libcurl` stack required by your toolchain

The build driver refreshes the current host build outputs automatically after every successful build.

## Binary Artifact Layout

Windows build:

- `artifacts/<Configuration>/lib/webspider.lib`
- `artifacts/<Configuration>/webspider_ffi.dll`
- `artifacts/<Configuration>/lib/webspider_ffi.lib`

Linux build:

- `artifacts/<Configuration>/lib/libwebspider.a`
- `artifacts/<Configuration>/libwebspider_ffi.so`

macOS build:

- `artifacts/<Configuration>/lib/libwebspider.a`
- `artifacts/<Configuration>/libwebspider_ffi.dylib`

## Quick Start

### Minimal Library Example

```cpp
#include <webspider/webspider.h>

int main() {
    webspider::CrawlRequest request = webspider::make_request("https://example.com");
    request.max_depth = 2;
    request.worker_count = 6;
    request.max_pages = 128;
    request.scope.stay_within_seed_hosts = true;
    request.filters.content_blacklist = {"login", "cart"};
    request.report_file = "example-report.txt";

    const webspider::CrawlResult result = webspider::crawl_now(request);
    webspider::write_text_report(request, result);
    return result.metrics.failed_requests == 0 ? 0 : 1;
}
```

### Callback-Based Example

```cpp
#include <iostream>
#include <webspider/webspider.h>

int main() {
    webspider::CrawlRequest request = webspider::make_request("https://example.com");
    request.max_depth = 1;
    request.worker_count = 4;
    request.scope.stay_within_seed_hosts = true;

    webspider::CrawlCallbacks callbacks;
    callbacks.on_task_started = [](const webspider::CrawlProgress& progress) {
        std::cout << "Scanning: " << progress.url << '\n';
    };
    callbacks.on_page_accepted = [](const webspider::CrawlPage& page) {
        std::cout << "Accepted: " << page.url << '\n';
    };
    callbacks.on_error = [](const webspider::CrawlError& error) {
        std::cout << "Error: " << error.url << " -> " << error.message << '\n';
    };
    callbacks.should_queue_url = [](std::string_view normalized_url, std::size_t depth) {
        return depth < 3 && normalized_url.find("logout") == std::string_view::npos;
    };

    webspider::Crawler crawler(callbacks);
    const webspider::CrawlResult result = crawler.crawl(request);
    webspider::write_text_report("callback-report.txt", request, result);
    return result.cancelled ? 2 : 0;
}
```

## Export And Automation

WebSpider can export data in several ways:

- text report for operators and manual review
- request JSON for configuration export
- result JSON for automation pipelines
- combined JSON report with request, result, metrics, and SDK version
- CSV page export for spreadsheets and BI tools

These helpers are exposed through `include/webspider/reportapi.h`.

## Multiprocess Note

There is one important behavior detail to keep in mind:

- `worker_count` is used directly by the native crawl engine
- `process_count` is currently used by the CLI-oriented multiprocess runner
- direct library calls through `webspider::crawl_now(...)`, `Crawler::crawl(...)`, and `ws_crawl(...)` currently execute in-process

If you need true multiprocess execution today, use the CLI path or build an external orchestration layer around the generated binaries.

## Versioning

This repository currently ships:

- SDK generation: `1`
- semantic version: `1.0.0`

Use `include/webspider/versionapi.h` or the C ABI version calls to inspect the
packaged library version at runtime.

## Cross-Language Integration

WebSpider ships a stable C ABI and a dedicated shared library for non-C++
consumers. This is the supported bridge for:

- Python
- Java
- Rust
- Go
- any other language with C FFI support

Reference integrations live in:

- `bindings/python`
- `bindings/java`
- `bindings/rust`
- `bindings/go`

Additional guidance:

- `docs/sdkspecification.md`
- `docs/sdkusage.md`
- `docs/languagebindings.md`

### Python

Use the ctypes wrapper in `bindings/python` when you need scripting, notebooks,
quick automation, or data-pipeline integration.

### Java

Use the JNA example in `bindings/java` when you need JVM integration without
writing JNI glue by hand.

### Rust

Use the example in `bindings/rust` as the base for a safe higher-level wrapper
crate over the stable C ABI.

### Go

Use the cgo example in `bindings/go` when you need service or worker
integration around the native crawler.

## CLI Example

The repository still ships a sample console frontend for quick runs and automation smoke tests:

```powershell
out\Release\WebSpider.exe `
  --url https://example.com `
  --depth 1 `
  --threads 4 `
  --max-pages 32 `
  --stay-within-seeds `
  --reportfile out\example-report.txt
```

Useful CLI switches:

- `--url <value>` repeatable seed URLs
- `--reportfile <path>` output report path
- `--depth <number>` recursion depth
- `--threads <number>` worker count
- `--max-pages <number>` crawl size limit
- `--timeout-ms <number>` per-request timeout
- `--allow-hosts <list>` host allow-list
- `--block-hosts <list>` host deny-list
- `--stay-within-seeds` keep crawl within seed hosts
- `--no-subdomains` require exact host matches
- `--header <Name: Value>` repeatable custom header
- `--user-agent <value>` override user-agent
- `--no-redirects` disable redirect following
- `--max-redirects <number>` redirect hop limit
- `--ca-bundle <path>` explicit CA bundle
- `--insecure` disable TLS peer verification

## Project Layout

- `include/webspider`
  Public library headers.
- `src/api`
  Public API implementation that adapts library calls to the internal engine.
- `src/core`
  Crawl scheduling, filtering, parsing, metrics, and report generation.
- `src/platform`
  `libcurl` bootstrap and HTTP transport.
- `src/support`
  Unicode, URL, timing, hashing, console, and CLI helpers.
- `src/app`
  Optional CLI frontend built on top of the library.
- `scripts`
  Cross-platform build automation used by VS Code tasks.
- `bindings`
  Reference integrations for Python, Java, Rust, and Go.
- `.vscode`
  Editor tasks, debugger launch profiles, and IntelliSense setup.
- `docs`
  Architecture, license audit, SDK, and language-binding notes.

## Architecture Highlights

- thread-safe queue and result management
- one reusable HTTP client per worker thread
- URL deduplication before queueing
- content deduplication by hashing extracted text
- deterministic report ordering
- cross-platform transport via `libcurl`
- Unicode-aware text handling and UTF-8 BOM report output
- stable C ABI layer over the native crawler core
- consistent static plus shared build artifact model

## Current Limitations

WebSpider is intentionally lightweight. The current supported build path does
not aim to be:

- a browser engine
- a JavaScript renderer
- a Selenium replacement
- a robots.txt policy engine
- a distributed crawl cluster

It is optimized for HTTP fetching and static HTML analysis.

## Licensing And Warranty

First-party WebSpider source files in this repository are authored by `SToFU SYSTEMS S.L.` and released under the MIT License. The project is provided `AS IS`, without warranties or conditions of any kind, express or implied, and should be used at your own risk.

GitHub license detection is driven by the root `LICENSE` file.

Third-party open-source dependencies used by the supported build path are documented in `docs/licenseaudit.md`.

SDK and cross-language integration guidance is documented in:

- `docs/sdkspecification.md`
- `docs/sdkusage.md`
- `docs/languagebindings.md`

## Verification

Verified on `2026-04-05` in this repository state:

- `py -3 scripts/buildproject.py --configuration Debug`
- `py -3 scripts/buildproject.py --configuration Release`
- runtime smoke test through the CLI example
- C ABI smoke test against the packaged Windows `webspider_ffi` shared library

The Linux and macOS build paths are implemented in the same script through `c++`, `ar`, and `pkg-config`, ready for the matching VS Code tasks on the corresponding host.
