# WebSpider SDK Usage

## Versioning

- current public SDK generation: `1`
- current semantic version: `1.0.0`
- C++ version API: `include/webspider/versionapi.h`
- C ABI version API: `include/webspider/capi.h`

The SDK generation is intended for broad integration guidance. The semantic
version is intended for release management and dependency tracking.

## Public API Layers

### Native C++

Use the C++ headers under `include/webspider` when you control the native
build and want the richest typed API:

- `webspider/webspider.h`
- `webspider/crawlmodels.h`
- `webspider/crawlapi.h`
- `webspider/reportapi.h`
- `webspider/urltools.h`
- `webspider/htmltools.h`
- `webspider/versionapi.h`

### Stable C ABI

Use `webspider/capi.h` when the library must be called from other languages
or from native consumers that want a stable FFI boundary.

The C ABI is exported through the `webspider_ffi` shared library and exposes:

- request allocation and configuration
- request validation
- synchronous crawl execution
- page and metrics inspection
- JSON export
- text, JSON, and CSV report writing
- version discovery

## Configuration Scenarios

The request model and C ABI let you control:

- one or many seed URLs
- recursion depth
- thread count
- process count
- total page budget
- report output path
- HTML retention
- timeout, redirects, user-agent, TLS verification, compression, CA bundle
- custom headers
- host allow/block lists
- seed-host scoping
- subdomain policy
- URL and content whitelist/blacklist filters

## Export Scenarios

The SDK supports several result-export paths:

- text report
  Human-readable operator report.
- JSON request export
  Share or inspect crawl configuration.
- JSON result export
  Consume crawl output in automation or external tooling.
- combined JSON report
  Bundle request, result, version, and metrics together.
- CSV result export
  Page table export for spreadsheets, BI, or ETL pipelines.

## Binary Outputs

### Windows

- static library: `artifacts/<Configuration>/lib/webspider.lib`
- C ABI shared library: `artifacts/<Configuration>/webspider_ffi.dll`
- C ABI import library: `artifacts/<Configuration>/lib/webspider_ffi.lib`

### Linux

- static library: `artifacts/<Configuration>/lib/libwebspider.a`
- C ABI shared library: `artifacts/<Configuration>/libwebspider_ffi.so`

### macOS

- static library: `artifacts/<Configuration>/lib/libwebspider.a`
- C ABI shared library: `artifacts/<Configuration>/libwebspider_ffi.dylib`

## Build Commands

### Windows

```powershell
py -3 scripts/buildproject.py --configuration Debug
py -3 scripts/buildproject.py --configuration Release
```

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

## Public Headers

The supported repository layout exports:

- `include/webspider/webspider.h`
  C++ umbrella header.
- `include/webspider/capi.h`
  Stable C ABI header for FFI.
- `include/webspider/*.h`
  Full public header tree for native and C consumers.
