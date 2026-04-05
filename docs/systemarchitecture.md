# Architecture Review

## Current Shape

The active repository is now organized around a reusable library-first architecture:

- `include/webspider`
  Stable public API consumed by applications and integrations.
- `src/api`
  Adapter layer that converts public requests and callbacks into internal engine hooks.
- `src/core`
  Crawl scheduling, filtering, HTML parsing, metrics, and report generation.
- `src/platform`
  `libcurl` initialization, CA bundle discovery, and HTTP transport.
- `src/support`
  Shared Unicode, URL, timing, hashing, console, and CLI helpers.
- `src/app`
  Thin sample CLI frontend that demonstrates library usage.

The primary product is now the crawler library itself. The CLI is intentionally small and depends on the same public API exposed to external consumers.

## Public Library Model

The library exposes four main groups of API:

- crawl configuration
  `CrawlRequest`, `HttpOptions`, `CrawlFilters`, `CrawlScope`
- crawl execution
  `Crawler`, `crawl_now`, `validate_request`, `make_request`
- crawl output
  `CrawlResult`, `CrawlPage`, `CrawlMetrics`, `WordStat`
- utilities
  `write_text_report`, `extract_links`, `html_to_text`, `normalize_url`, `resolve_url`

This gives consumers both a high-level one-shot entry point and a stateful crawler object for callback-driven runs and cancellation.

## Internal Flow

The runtime pipeline now works like this:

1. a public request is validated and normalized
2. the API layer builds internal crawl settings and keyword filters
3. seed URLs are normalized and scheduled
4. worker threads fetch pages through one `HttpClient` per thread
5. HTML is converted to plain text and links are extracted
6. deduplication, scope checks, filters, and callback vetoes are applied
7. accepted pages and metrics are aggregated
8. final results are projected back into the public result model

## Concurrency Review

The active implementation is designed for safe multithreaded crawling:

- pending task access is serialized by a mutex
- worker wakeups use a condition variable instead of polling
- crawl completion is coordinated through active-worker tracking
- accepted page storage is serialized
- duplicate-content hashing is serialized
- cancellation wakes sleeping workers and drains queued work safely

This is a major step up from the older legacy implementation that mixed scheduling and shared state less safely.

## Performance Review

The current speedups come from:

- in-memory downloads through `libcurl`
- one reusable HTTP client per worker thread
- URL deduplication before queueing
- content deduplication after text extraction
- no external converter process
- no browser automation layer in the supported path
- no busy-wait loops

The design intentionally favors predictable native crawling over full browser rendering.

## Build Review

The supported build path is now VS Code-first and intentionally direct:

- `.vscode/tasks.json`
  defines the editor build, clean, and smoke-run workflow
- `.vscode/launch.json`
  launches the sample CLI without an extra generator layer
- `.vscode/c_cpp_properties.json`
  keeps IntelliSense aligned with the supported include paths and language mode
- `scripts/buildproject.py`
  builds the static library and optional CLI directly with the native compiler on each host

Consumers now integrate the library more explicitly:

- add `include/` as a public header root
- link the generated static library from `artifacts/<Configuration>/lib`
- link the `libcurl` stack required by their local compiler environment

## Tradeoffs

The active crawler intentionally does not aim to behave like a browser:

- JavaScript-rendered pages are not executed
- there is no DOM engine
- there is no `robots.txt` implementation yet
- advanced cookie/session/browser emulation is out of scope

That tradeoff keeps the library lightweight, cross-platform, fast to build, and much easier to integrate into native tooling.
