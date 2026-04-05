//==============================================================================
// File: support/consolesetup.cpp
// Description:
// Implements the lightweight console bootstrap used by the executable before
// it prints any user-facing messages.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

// Standard Library headers
#include <clocale>

// Project headers
#include "support/consolesetup.h"

namespace webspider::support {

//==============================================================================
// Function: configure_console
// Description:
// Applies the user-preferred C locale so standard streams use the process
// environment settings for localized text handling.
// Returns:
//      true when the locale was set successfully, otherwise false.
//==============================================================================
bool configure_console() {
    // Ask the CRT to use the environment-selected locale for all categories.
    return std::setlocale(LC_ALL, "") != nullptr;
}

}  // namespace webspider::support

