//==============================================================================
// File: bindings/rust/src/main.rs
// Description:
// Minimal Rust FFI example for consuming the stable WebSpider C ABI.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int, c_void};

#[link(name = "webspider_ffi")]
extern "C" {
    fn ws_request_create() -> *mut c_void;
    fn ws_request_destroy(request: *mut c_void);
    fn ws_request_add_seed_url(request: *mut c_void, url: *const c_char) -> c_int;
    fn ws_request_set_worker_count(request: *mut c_void, worker_count: usize) -> c_int;
    fn ws_request_set_process_count(request: *mut c_void, process_count: usize) -> c_int;
    fn ws_request_set_max_depth(request: *mut c_void, max_depth: usize) -> c_int;
    fn ws_request_set_max_pages(request: *mut c_void, max_pages: usize) -> c_int;
    fn ws_request_set_stay_within_seed_hosts(request: *mut c_void, enabled: c_int) -> c_int;
    fn ws_crawl(request: *const c_void, error_message: *mut *mut c_char) -> *mut c_void;
    fn ws_result_destroy(result: *mut c_void);
    fn ws_result_to_json(result: *const c_void) -> *mut c_char;
    fn ws_string_free(text: *mut c_char);
}

//==============================================================================
// Function: take_owned_string
// Description:
// Converts one library-owned UTF-8 string into a Rust String and then frees
// the original native allocation.
// Parameters:
//      pointer - [in] Native string pointer returned by the C ABI.
// Returns:
//      Rust-owned String value.
//==============================================================================
unsafe fn take_owned_string(pointer: *mut c_char) -> String {
    if pointer.is_null() {
        return String::new();
    }

    let value = CStr::from_ptr(pointer).to_string_lossy().into_owned();
    ws_string_free(pointer);
    value
}

//==============================================================================
// Function: main
// Description:
// Runs a simple crawl and prints the returned JSON payload.
//==============================================================================
fn main() {
    unsafe {
        let request = ws_request_create();
        if request.is_null() {
            panic!("Unable to allocate a WebSpider request.");
        }

        let seed_url = CString::new("https://example.com").unwrap();
        ws_request_add_seed_url(request, seed_url.as_ptr());
        ws_request_set_worker_count(request, 4);
        ws_request_set_process_count(request, 1);
        ws_request_set_max_depth(request, 1);
        ws_request_set_max_pages(request, 16);
        ws_request_set_stay_within_seed_hosts(request, 1);

        let mut error_message: *mut c_char = std::ptr::null_mut();
        let result = ws_crawl(request, &mut error_message);
        ws_request_destroy(request);

        if result.is_null() {
            panic!("{}", take_owned_string(error_message));
        }

        let json_pointer = ws_result_to_json(result);
        let json_text = take_owned_string(json_pointer);
        ws_result_destroy(result);

        println!("{}", json_text);
    }
}
