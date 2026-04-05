# WebSpider Language Bindings

WebSpider exposes a stable C ABI through `webspider_ffi`, which makes it easy
to integrate into Python, Java, Rust, Go, and other FFI-capable environments.

## Shared Library Names

- Windows: `webspider_ffi.dll`
- Linux: `libwebspider_ffi.so`
- macOS: `libwebspider_ffi.dylib`

## Shared Header

Use:

- `include/webspider/capi.h`

## Included Examples

- Python ctypes wrapper:
  `bindings/python/webspider.py`
- Python runnable example:
  `bindings/python/example.py`
- Java JNA example:
  `bindings/java/webspiderjnaexample.java`
- Rust FFI example:
  `bindings/rust/src/main.rs`
- Go cgo example:
  `bindings/go/main.go`

## Python

Recommended when you need scripting, notebooks, data pipelines, or quick
automation around crawl results.

Typical flow:

1. Build the shared library on the current host.
2. Import `bindings/python/webspider.py`.
3. Call `WebSpiderLibrary().crawl_json(...)`.

## Java

Recommended when you need JVM integration inside backend services, ETL jobs,
or desktop tooling.

The sample uses JNA so you do not need to write JNI glue manually. Add JNA to
your build, place the shared library on the runtime library path, and start
from `bindings/java/webspiderjnaexample.java`.

## Rust

Recommended when you need a safe systems-language wrapper while still consuming
the packaged binary library.

Start from `bindings/rust/Cargo.toml` and `bindings/rust/src/main.rs`, then
replace the small manual FFI surface with your own typed wrapper module.

## Go

Recommended when you need service integration, workers, or orchestration code
around the native crawler.

The sample uses cgo and points directly at the repository `include/` and
`artifacts/Release` layout. Start from `bindings/go/main.go` and adapt the
`#cgo` search paths to your deployment environment.

## Integration Pattern

Across languages the recommended pattern is the same:

1. Create and configure a request handle.
2. Validate the request.
3. Run `ws_crawl`.
4. Read JSON or page fields from the result.
5. Export text, JSON, or CSV reports when needed.
