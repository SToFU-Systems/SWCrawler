//==============================================================================
// File: bindings/java/webspiderjnaexample.java
// Description:
// JNA-based Java example for consuming the stable WebSpider C ABI.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

import com.sun.jna.Library;
import com.sun.jna.Native;
import com.sun.jna.Pointer;
import com.sun.jna.ptr.PointerByReference;

public final class webspiderjnaexample {
    //==========================================================================
    // Interface: WebSpiderLibrary
    // Description:
    // Declares the small subset of the WebSpider C ABI used by this example.
    //==========================================================================
    public interface WebSpiderLibrary extends Library {
        WebSpiderLibrary INSTANCE = Native.load("webspider_ffi", WebSpiderLibrary.class);

        Pointer ws_request_create();
        void ws_request_destroy(Pointer request);
        int ws_request_add_seed_url(Pointer request, String url);
        int ws_request_set_worker_count(Pointer request, long workerCount);
        int ws_request_set_process_count(Pointer request, long processCount);
        int ws_request_set_max_depth(Pointer request, long maxDepth);
        int ws_request_set_max_pages(Pointer request, long maxPages);
        int ws_request_set_stay_within_seed_hosts(Pointer request, int enabled);
        Pointer ws_crawl(Pointer request, PointerByReference errorMessage);
        Pointer ws_result_to_json(Pointer result);
        void ws_result_destroy(Pointer result);
        void ws_string_free(Pointer text);
        Pointer ws_version_string();
    }

    //==========================================================================
    // Function: takeOwnedString
    // Description:
    // Converts one library-owned UTF-8 buffer into a Java String and releases
    // the original native allocation.
    // Parameters:
    //      pointer - [in] Native pointer returned by the C ABI.
    // Returns:
    //      Java string value.
    //==========================================================================
    private static String takeOwnedString(Pointer pointer) {
        if (pointer == null) {
            return "";
        }

        String value = pointer.getString(0, "UTF-8");
        WebSpiderLibrary.INSTANCE.ws_string_free(pointer);
        return value;
    }

    //==========================================================================
    // Function: main
    // Description:
    // Runs a simple crawl and prints the returned JSON payload.
    // Parameters:
    //      args - [in] Unused command-line arguments.
    //==========================================================================
    public static void main(String[] args) {
        Pointer request = WebSpiderLibrary.INSTANCE.ws_request_create();
        if (request == null) {
            throw new IllegalStateException("Unable to allocate a WebSpider request.");
        }

        try {
            WebSpiderLibrary.INSTANCE.ws_request_add_seed_url(request, "https://example.com");
            WebSpiderLibrary.INSTANCE.ws_request_set_worker_count(request, 4);
            WebSpiderLibrary.INSTANCE.ws_request_set_process_count(request, 1);
            WebSpiderLibrary.INSTANCE.ws_request_set_max_depth(request, 1);
            WebSpiderLibrary.INSTANCE.ws_request_set_max_pages(request, 16);
            WebSpiderLibrary.INSTANCE.ws_request_set_stay_within_seed_hosts(request, 1);

            PointerByReference errorMessage = new PointerByReference();
            Pointer result = WebSpiderLibrary.INSTANCE.ws_crawl(request, errorMessage);
            if (result == null) {
                throw new IllegalStateException(takeOwnedString(errorMessage.getValue()));
            }

            try {
                Pointer jsonPointer = WebSpiderLibrary.INSTANCE.ws_result_to_json(result);
                System.out.println(takeOwnedString(jsonPointer));
            } finally {
                WebSpiderLibrary.INSTANCE.ws_result_destroy(result);
            }
        } finally {
            WebSpiderLibrary.INSTANCE.ws_request_destroy(request);
        }
    }
}
