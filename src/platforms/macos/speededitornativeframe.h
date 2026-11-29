// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <atomic>
#include <mutex>
#include <initializer_list>
namespace Unbound::MacSpeedEditorNativeFrame {
// ABI shared by native data-slot forwarders. The router returns the unchanged
// original target; all captured arguments and callee-saved registers survive.
struct Frame {
    std::uintptr_t arguments[4];
    std::uintptr_t preserved[10];
    std::uintptr_t frame,link;
};
static_assert(sizeof(Frame)==128,"ARM64 native forwarding frame ABI");
// Immutable after publication. The hot path uses x16/x17 only and reaches C++
// exclusively for a guarded caller PC. Original and PC values survive release
// because an in-flight caller may already have fetched the replacement entry.
struct FastPass {
    std::array<std::atomic<std::uintptr_t>,9> words{};
    std::mutex mutex;
    bool initialize(std::uintptr_t original,std::initializer_list<std::uintptr_t> callers) {
        if(!original || callers.size()>8)return false;
        std::lock_guard<std::mutex> lock(mutex);
        if(words[0].load(std::memory_order_acquire)) {
            if(words[0].load()!=original)return false;
            std::size_t index=1;for(const auto caller:callers)if(words[index++].load()!=caller)return false;
            for(;index<words.size();++index)if(words[index].load())return false;
            return true;
        }
        std::size_t index=1;for(const auto caller:callers)words[index++].store(caller,std::memory_order_relaxed);
        words[0].store(original,std::memory_order_release);return true;
    }
};
static_assert(sizeof(std::atomic<std::uintptr_t>)==8,"ARM64 fast-pass table ABI");
static_assert(offsetof(FastPass,words)==0,"ARM64 fast-pass table base");
}
#if defined(__aarch64__)
#define OPENGATE_SPEED_EDITOR_NATIVE_FRAME_BODY(router) \
        "sub sp, sp, #128\n" \
        "stp x0, x1, [sp, #0]\n" "stp x2, x3, [sp, #16]\n" \
        "stp x19, x20, [sp, #32]\n" "stp x21, x22, [sp, #48]\n" \
        "stp x23, x24, [sp, #64]\n" "stp x25, x26, [sp, #80]\n" \
        "stp x27, x28, [sp, #96]\n" "stp x29, x30, [sp, #112]\n" \
        "mov x0, sp\n" "bl _" #router "\n" "mov x16, x0\n" \
        "ldp x0, x1, [sp, #0]\n" "ldp x2, x3, [sp, #16]\n" \
        "ldp x19, x20, [sp, #32]\n" "ldp x21, x22, [sp, #48]\n" \
        "ldp x23, x24, [sp, #64]\n" "ldp x25, x26, [sp, #80]\n" \
        "ldp x27, x28, [sp, #96]\n" "ldp x29, x30, [sp, #112]\n" \
        "add sp, sp, #128\n" "br x16\n"
#define OPENGATE_SPEED_EDITOR_NATIVE_FRAME(router) \
    __asm__ volatile(OPENGATE_SPEED_EDITOR_NATIVE_FRAME_BODY(router));
#define OPENGATE_SPEED_EDITOR_NATIVE_FAST_FRAME(table,router) \
    __asm__ volatile( \
        "adrp x16, _" #table "@PAGE\n" "add x16, x16, _" #table "@PAGEOFF\n" \
        "ldar x17, [x16]\n" \
        "ldr x17, [x16, #8]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #16]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #24]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #32]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #40]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #48]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #56]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldr x17, [x16, #64]\n" "cmp x30, x17\n" "b.eq 1f\n" \
        "ldar x16, [x16]\n" "br x16\n" "1:\n" \
        OPENGATE_SPEED_EDITOR_NATIVE_FRAME_BODY(router));
#endif
