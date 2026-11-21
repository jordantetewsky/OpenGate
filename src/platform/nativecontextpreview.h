// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandidentity.h"
#include <functional>
namespace Unbound::NativeContextPreview {
// Copied platform evidence for presentation; never a request to move native focus.
struct Snapshot {NativeCommandIdentity::Context active;QString reason;};
using Provider=std::function<Snapshot()>;
}
