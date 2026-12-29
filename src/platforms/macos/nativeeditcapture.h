// SPDX-License-Identifier: MIT
#pragma once
#include <functional>

namespace Unbound {
// One native edit owns its preview until completion or loss of the transaction.
// Only commit may change the document. A step is a signed frame increment.
struct NativeEditCapture {
    std::function<bool()> commit;
    std::function<void(int)> step;
    std::function<void()> clear;
};
}
