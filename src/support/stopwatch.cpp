//==============================================================================
// File: support/stopwatch.cpp
// Description:
// Implements the stopwatch helper used to capture crawl and request durations.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Project headers
#include "support/stopwatch.h"

namespace webspider::support {

//==============================================================================
// Function: Stopwatch::Stopwatch
// Description:
// Starts the stopwatch immediately so callers can measure elapsed time without
// an extra setup call.
//==============================================================================
Stopwatch::Stopwatch() {
    // Initialize the stopwatch to the current point in monotonic time.
    restart();
}

//==============================================================================
// Function: Stopwatch::elapsed_ms
// Description:
// Calculates the elapsed time between the stored start point and now.
// Returns:
//      Milliseconds measured by the steady clock.
//==============================================================================
std::uint64_t Stopwatch::elapsed_ms() const {
    // Use the steady clock to avoid skew caused by wall-clock adjustments.
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time_)
            .count());
}

//==============================================================================
// Function: Stopwatch::restart
// Description:
// Restarts the stopwatch from the current steady-clock timestamp.
//==============================================================================
void Stopwatch::restart() {
    // Capture a fresh monotonic start time for the next measurement interval.
    start_time_ = std::chrono::steady_clock::now();
}

}  // namespace webspider::support

