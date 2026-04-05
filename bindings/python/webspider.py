#==============================================================================
# File: bindings/python/webspider.py
# Description:
# Lightweight Python ctypes wrapper for the stable WebSpider C ABI.
#
# Copyright (c) 2026 SToFU SYSTEMS S.L.
# This file is the intellectual property of SToFU SYSTEMS S.L.
# Distributed under the MIT License on an "AS IS" basis, without warranties
# or conditions of any kind. Use at your own risk. See LICENSE for details.
#==============================================================================

from __future__ import annotations

import ctypes
import json
import platform
from pathlib import Path


#==============================================================================
# Function: _resolve_default_library_path
# Description:
# Resolves the shared library path for the current host OS inside the repository
# build-artifacts tree.
# Returns:
#      Absolute shared library path for the current host.
#==============================================================================
def _resolve_default_library_path() -> Path:
    root = Path(__file__).resolve().parents[2]
    system_name = platform.system().lower()
    if system_name == "windows":
        return root / "artifacts" / "Release" / "webspider_ffi.dll"
    if system_name == "linux":
        return root / "artifacts" / "Release" / "libwebspider_ffi.so"
    if system_name == "darwin":
        return root / "artifacts" / "Release" / "libwebspider_ffi.dylib"

    raise RuntimeError(f"Unsupported platform: {platform.system()}")


#==============================================================================
# Class: WebSpiderLibrary
# Description:
# Small Python facade over the stable WebSpider C ABI for request creation,
# crawling, and JSON export.
#==============================================================================
class WebSpiderLibrary:
    #==========================================================================
    # Function: __init__
    # Description:
    # Loads the shared library and configures the ctypes signatures used by the
    # wrapper.
    # Parameters:
    #      library_path - [in,optional] Explicit shared library path.
    #==========================================================================
    def __init__(self, library_path: str | Path | None = None) -> None:
        resolved_path = Path(library_path) if library_path is not None else _resolve_default_library_path()
        self._library = ctypes.CDLL(str(resolved_path))
        self._configure_signatures()

    #==========================================================================
    # Function: _configure_signatures
    # Description:
    # Declares the ctypes signatures once so Python can marshal arguments and
    # return values correctly.
    #==========================================================================
    def _configure_signatures(self) -> None:
        self._library.ws_request_create.restype = ctypes.c_void_p
        self._library.ws_request_destroy.argtypes = [ctypes.c_void_p]
        self._library.ws_request_add_seed_url.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
        self._library.ws_request_add_seed_url.restype = ctypes.c_int
        self._library.ws_request_set_worker_count.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        self._library.ws_request_set_worker_count.restype = ctypes.c_int
        self._library.ws_request_set_process_count.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        self._library.ws_request_set_process_count.restype = ctypes.c_int
        self._library.ws_request_set_max_depth.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        self._library.ws_request_set_max_depth.restype = ctypes.c_int
        self._library.ws_request_set_max_pages.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        self._library.ws_request_set_max_pages.restype = ctypes.c_int
        self._library.ws_request_set_stay_within_seed_hosts.argtypes = [ctypes.c_void_p, ctypes.c_int]
        self._library.ws_request_set_stay_within_seed_hosts.restype = ctypes.c_int
        self._library.ws_request_validate.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
        self._library.ws_request_validate.restype = ctypes.c_int
        self._library.ws_request_to_json.argtypes = [ctypes.c_void_p]
        self._library.ws_request_to_json.restype = ctypes.c_void_p
        self._library.ws_crawl.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
        self._library.ws_crawl.restype = ctypes.c_void_p
        self._library.ws_result_destroy.argtypes = [ctypes.c_void_p]
        self._library.ws_result_to_json.argtypes = [ctypes.c_void_p]
        self._library.ws_result_to_json.restype = ctypes.c_void_p
        self._library.ws_result_write_json_report.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
        self._library.ws_result_write_json_report.restype = ctypes.c_int
        self._library.ws_string_free.argtypes = [ctypes.c_void_p]
        self._library.ws_string_free.restype = None
        self._library.ws_version_string.restype = ctypes.c_char_p

    #==========================================================================
    # Function: version
    # Description:
    # Returns the semantic library version reported by the shared library.
    # Returns:
    #      Semantic version string.
    #==========================================================================
    def version(self) -> str:
        return ctypes.cast(self._library.ws_version_string(), ctypes.c_char_p).value.decode("utf-8")

    #==========================================================================
    # Function: crawl_json
    # Description:
    # Executes a crawl and returns the combined request plus result JSON
    # document as a Python dictionary.
    # Parameters:
    #      seed_urls     - [in] Iterable of UTF-8 seed URLs.
    #      worker_count  - [in] Worker thread count.
    #      process_count - [in] Worker process count.
    #      max_depth     - [in] Maximum recursion depth.
    #      max_pages     - [in] Maximum number of scheduled pages.
    # Returns:
    #      Parsed JSON dictionary produced by the C ABI.
    #==========================================================================
    def crawl_json(
        self,
        seed_urls: list[str],
        worker_count: int = 4,
        process_count: int = 1,
        max_depth: int = 1,
        max_pages: int = 64,
    ) -> dict:
        request = self._library.ws_request_create()
        if not request:
            raise RuntimeError("Unable to allocate a WebSpider request.")

        try:
            for seed_url in seed_urls:
                if not self._library.ws_request_add_seed_url(request, seed_url.encode("utf-8")):
                    raise RuntimeError(f"Unable to add seed URL: {seed_url}")

            self._library.ws_request_set_worker_count(request, worker_count)
            self._library.ws_request_set_process_count(request, process_count)
            self._library.ws_request_set_max_depth(request, max_depth)
            self._library.ws_request_set_max_pages(request, max_pages)
            self._library.ws_request_set_stay_within_seed_hosts(request, 1)

            error_pointer = ctypes.c_void_p()
            if not self._library.ws_request_validate(request, ctypes.byref(error_pointer)):
                raise RuntimeError(self._take_owned_string(error_pointer))

            result_handle = self._library.ws_crawl(request, ctypes.byref(error_pointer))
            if not result_handle:
                raise RuntimeError(self._take_owned_string(error_pointer))

            try:
                json_pointer = self._library.ws_result_to_json(result_handle)
                if not json_pointer:
                    raise RuntimeError("Unable to export the crawl result to JSON.")

                json_text = self._take_owned_string(ctypes.c_void_p(json_pointer))
                return json.loads(json_text)
            finally:
                self._library.ws_result_destroy(result_handle)
        finally:
            self._library.ws_request_destroy(request)

    #==========================================================================
    # Function: _take_owned_string
    # Description:
    # Converts one library-allocated UTF-8 string into Python text and frees
    # the original buffer.
    # Parameters:
    #      pointer - [in,out] ctypes pointer that owns a library string.
    # Returns:
    #      Decoded Python string.
    #==========================================================================
    def _take_owned_string(self, pointer: ctypes.c_void_p) -> str:
        if pointer.value is None:
            return ""

        value = ctypes.cast(pointer, ctypes.c_char_p).value.decode("utf-8")
        self._library.ws_string_free(pointer)
        return value
