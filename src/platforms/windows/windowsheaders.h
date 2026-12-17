// SPDX-License-Identifier: MIT
#pragma once
#include <windows.h>
#include <objbase.h>

// Shared Qt code uses these names as C++ identifiers. Load the SDK headers
// that define them before compiling any shared headers in a Windows target.
#undef interface
#undef small
