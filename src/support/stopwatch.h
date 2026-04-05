//==============================================================================
// File: support/stopwatch.h
// Description:
// Declares small timing utilities used to measure crawl and request durations.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

#include <chrono>
#include <cstdint>

namespace webspider::support {

//==============================================================================
// Class: Stopwatch
// Description:
// Tracks elapsed time with a monotonic clock so crawl metrics are stable even
// if the system wall clock changes during execution.
//==============================================================================
class Stopwatch {
public:
    //==========================================================================
    // Function: Stopwatch
    // Description:
    // Creates a stopwatch and starts timing immediately.
    //==========================================================================
    Stopwatch();

    //==========================================================================
    // Function: elapsed_ms
    // Description:
    // Returns the number of milliseconds elapsed since the last start or
    // restart operation.
    // Returns:
    //      Milliseconds measured by the steady clock.
    //==========================================================================
    [[nodiscard]] std::uint64_t elapsed_ms() const;

    //==========================================================================
    // Function: restart
    // Description:
    // Resets the stopwatch start point to the current steady-clock time.
    //==========================================================================
    void restart();

private:
    std::chrono::steady_clock::time_point start_time_;
};

}  // namespace webspider::support

