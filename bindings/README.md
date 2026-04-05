# WebSpider Language Bindings

This folder contains reference integrations for the stable `webspider_ffi`
shared library and the `include/webspider/capi.h` C ABI.

## Supported Integration Pattern

1. Build the project on the target host with `scripts/buildproject.py`.
2. Use the matching shared library:
   - Windows: `artifacts/<Configuration>/webspider_ffi.dll`
   - Linux: `artifacts/<Configuration>/libwebspider_ffi.so`
   - macOS: `artifacts/<Configuration>/libwebspider_ffi.dylib`
3. Include `include/webspider/capi.h`.
4. Use the example for your language as the starting point.

## Included Examples

- `python`
  `ctypes` wrapper plus a runnable example.
- `java`
  JNA-based example for JVM applications.
- `rust`
  Minimal FFI example that links to the shared library.
- `go`
  `cgo` example for Go applications.
