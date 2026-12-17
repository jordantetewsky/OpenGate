// SPDX-License-Identifier: MIT
#pragma once
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shobjidl.h>

// Shared Qt code uses these names as C++ identifiers. Load the SDK headers
// that define them before compiling any shared headers in a Windows target.
#undef interface
#undef small
