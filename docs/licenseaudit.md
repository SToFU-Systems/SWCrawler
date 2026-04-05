# Third-Party License Audit

Audit date: `2026-04-05`

## First-Party Source

The first-party source code in this repository is authored by `SToFU SYSTEMS S.L.`.

Current first-party licensing model:

- ownership remains with `SToFU SYSTEMS S.L.`
- repository distribution is under the MIT License
- source files explicitly state the `AS IS` and no-warranty disclaimer
- the root `LICENSE` file is provided so GitHub can detect and display the project license

This means the code remains the intellectual property of `SToFU SYSTEMS S.L.`, while redistribution and use of the repository are permitted under MIT terms.

## Supported Open-Source Dependencies

The maintained build path depends on the following open-source components:

- C++ standard library from the selected compiler toolchain
- `libcurl`
- `OpenSSL` when used as the local `libcurl` TLS backend
- `zlib` when used by the local `libcurl` package for compression support

On Windows, the executable may also link system libraries such as:

- `ws2_32`
- `wldap32`
- `crypt32`

These are operating-system libraries, not bundled third-party redistributables.

## Dependency Roles

### libcurl

Used for:

- HTTP and HTTPS transport
- URL normalization
- relative URL resolution

License status:

- open-source
- suitable for redistribution in the supported build path

### OpenSSL

Used for:

- TLS support through the local `libcurl` build

License status:

- open-source
- suitable for redistribution in the supported build path

### zlib

Used for:

- compressed HTTP content support through the local `libcurl` build

License status:

- open-source
- suitable for redistribution in the supported build path

## Repository Distribution Status

The supported repository no longer ships:

- bundled commercial HTML conversion tools
- bundled browser runtimes
- legacy vendor caches
- unused third-party source snapshots in the active build path

This keeps the supported tree aligned with freely redistributable open-source dependencies only.

## Current Packaging Notes

On the verified Windows machine, the direct VS Code build uses the default local package source:

- `%USERPROFILE%\\.nuget\\packages\\curl-static\\1.0.6\\build\\native\\`

On Linux, the supported path expects a system `libcurl` development package discoverable through `pkg-config`.

These dependency locations are treated as local machine dependencies, not as vendored repository content.

## Conclusion

The current maintained WebSpider distribution path is aligned with the user's licensing requirement:

- first-party code is explicitly marked and MIT-licensed
- warranty disclaimers are present
- the root license file is provided
- active third-party dependencies are open-source and freely redistributable
