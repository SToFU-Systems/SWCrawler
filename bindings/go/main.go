//==============================================================================
// File: bindings/go/main.go
// Description:
// Minimal Go cgo example for consuming the stable WebSpider C ABI.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

package main

/*
#cgo CFLAGS: -I../../../include
#cgo windows LDFLAGS: -L../../../artifacts/Release/lib -lwebspider_ffi
#cgo linux LDFLAGS: -L../../../artifacts/Release -lwebspider_ffi
#cgo darwin LDFLAGS: -L../../../artifacts/Release -lwebspider_ffi
#include <stdlib.h>
#include "webspider/capi.h"
*/
import "C"

import (
	"fmt"
	"unsafe"
)

//==============================================================================
// Function: takeOwnedString
// Description:
// Converts one library-owned UTF-8 buffer into a Go string and then releases
// the original allocation.
// Parameters:
//      pointer - [in] Native pointer returned by the C ABI.
// Returns:
//      Go string value.
//==============================================================================
func takeOwnedString(pointer *C.char) string {
	if pointer == nil {
		return ""
	}

	value := C.GoString(pointer)
	C.ws_string_free(pointer)
	return value
}

//==============================================================================
// Function: main
// Description:
// Runs a simple crawl and prints the returned JSON payload.
//==============================================================================
func main() {
	request := C.ws_request_create()
	if request == nil {
		panic("Unable to allocate a WebSpider request.")
	}
	defer C.ws_request_destroy(request)

	seedURL := C.CString("https://example.com")
	defer C.free(unsafe.Pointer(seedURL))

	C.ws_request_add_seed_url(request, seedURL)
	C.ws_request_set_worker_count(request, 4)
	C.ws_request_set_process_count(request, 1)
	C.ws_request_set_max_depth(request, 1)
	C.ws_request_set_max_pages(request, 16)
	C.ws_request_set_stay_within_seed_hosts(request, 1)

	var errorMessage *C.char
	result := C.ws_crawl(request, &errorMessage)
	if result == nil {
		panic(takeOwnedString(errorMessage))
	}
	defer C.ws_result_destroy(result)

	jsonText := takeOwnedString(C.ws_result_to_json(result))
	fmt.Println(jsonText)
}
