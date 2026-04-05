//==============================================================================
// File: support/consolesetup.h
// Description:
// Declares console-related helpers used to prepare the process locale for
// Unicode-friendly text input and output.
//
// Copyright (c) 2026 SToFU SYSTEMS S.L.
// This file is the intellectual property of SToFU SYSTEMS S.L.
// Distributed under the MIT License on an "AS IS" basis, without warranties
// or conditions of any kind. Use at your own risk. See LICENSE for details.
//==============================================================================

#pragma once

namespace webspider::support {

//==============================================================================
// Function: configure_console
// Description:
// Applies best-effort locale configuration so the console can display and
// accept localized text more reliably across supported platforms.
// Returns:
//      true when the locale was applied, otherwise false.
//==============================================================================
bool configure_console();

}  // namespace webspider::support

