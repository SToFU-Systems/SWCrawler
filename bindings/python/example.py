#==============================================================================
# File: bindings/python/example.py
# Description:
# Runnable Python example that loads the shared library through ctypes and
# executes a simple crawl.
#
# Copyright (c) 2026 SToFU SYSTEMS S.L.
# This file is the intellectual property of SToFU SYSTEMS S.L.
# Distributed under the MIT License on an "AS IS" basis, without warranties
# or conditions of any kind. Use at your own risk. See LICENSE for details.
#==============================================================================

from __future__ import annotations

import json

from webspider import WebSpiderLibrary


#==============================================================================
# Function: main
# Description:
# Runs a simple crawl through the Python ctypes wrapper and prints a compact
# JSON summary to stdout.
# Returns:
#      Process exit code.
#==============================================================================
def main() -> int:
    library = WebSpiderLibrary()
    result = library.crawl_json(
        seed_urls=["https://example.com"],
        worker_count=4,
        process_count=1,
        max_depth=1,
        max_pages=16,
    )

    print(json.dumps(
        {
            "version": library.version(),
            "accepted_pages": result["result"]["metrics"]["completed_pages"],
            "scheduled_urls": result["result"]["metrics"]["scheduled_urls"],
            "elapsed_ms": result["result"]["elapsed_ms"],
        },
        indent=2,
    ))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
