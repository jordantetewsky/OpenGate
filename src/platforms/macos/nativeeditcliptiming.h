// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittiming.h"
#include "nativeclipcolorrecord.h"

namespace Unbound {
// The edit transaction reads Sm2TiItem's Start and Duration together. The
// viewer's read-only scene lookup must also compile without the ARM64 history ABI.
struct NativeEditClipTiming {
    struct Span {NativeEditTiming::Position start,duration;};
    static_assert(sizeof(Span)==32,"Resolve ARM64 clip span");
    static std::optional<Span> read(const MacClipColor::Target &target) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline || !target.current())return {};
        Span value{};
        if(!MacNativeImageVerification::copyMemory(quintptr(target.model.data())+0x188,&value,sizeof(value)) ||
           !value.start.whole() || !value.duration.whole())return {};
        return value;
    }
};
}
