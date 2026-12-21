// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <memory>

namespace Unbound::MacNativeCompoundIdentity {
// Retains a genuine native shared handle so a closed compound's allocation
// cannot be mistaken for a replacement. It does not own undo-stack policy.
inline std::shared_ptr<void> retain(std::uintptr_t slide,std::uintptr_t control) {
    std::uintptr_t object=0;std::uint64_t counts=0;unsigned char flags=0;
    using MacNativeImageVerification::copyMemory;
    if(!control || !copyMemory(control,&object,8) || !object ||
       !copyMemory(control+0x10,&counts,8) || !copyMemory(control+0x20,&flags,1) || (flags&1))return {};
    const auto weak=std::uint32_t(counts),strong=std::uint32_t(counts>>32);
    if(!strong || strong>weak || weak>=0x7ffffffeU || strong>=0x7ffffffeU)return {};
    using Retain=std::uint64_t (*)(void *,std::int64_t);
    reinterpret_cast<Retain>(slide+0x100058bc8ULL)(reinterpret_cast<void *>(control+0x10),0x100000001LL);
    const auto release=[slide](void *value) {
        reinterpret_cast<void (*)(void **)>(slide+0x1002adcb8ULL)(&value);
    };
    // shared_ptr invokes release if its own bookkeeping allocation throws.
    return std::shared_ptr<void>(reinterpret_cast<void *>(control),release);
}
}
