// SPDX-License-Identifier: MIT
#include <cstdio>
#include "../../../src/platforms/macos/speededitornativeframe.h"

// Execute the production forwarding macros against an assembly target/caller.
// The existing native-frame fixture owns FastPass table lifecycle coverage.
using Frame = Unbound::MacSpeedEditorNativeFrame::Frame;
struct Snapshot {
    Frame frame;
    std::uintptr_t stack, result;
    std::uintptr_t vectors[8];
};
static_assert(offsetof(Snapshot, stack) == 128 && offsetof(Snapshot, vectors) == 144);
extern "C" {
Unbound::MacSpeedEditorNativeFrame::FastPass FixtureAbiFastPass;
Snapshot FixtureAbiTargetSnapshot{};
unsigned FixtureAbiTargetCalls = 0;
}
static unsigned routed = 0;
static Frame observed{};

#if defined(__aarch64__)
// x9 is a scratch destination pointer; x10 is scratch only. This records the
// state actually received by the original target, without a C++ prologue.
#define ABI_RECORD \
    "stp x0, x1, [x9, #0]\n" "stp x2, x3, [x9, #16]\n" \
    "stp x19, x20, [x9, #32]\n" "stp x21, x22, [x9, #48]\n" \
    "stp x23, x24, [x9, #64]\n" "stp x25, x26, [x9, #80]\n" \
    "stp x27, x28, [x9, #96]\n" "stp x29, x30, [x9, #112]\n" \
    "mov x10, sp\n" "str x10, [x9, #128]\n" \
    "stp d8, d9, [x9, #144]\n" "stp d10, d11, [x9, #160]\n" \
    "stp d12, d13, [x9, #176]\n" "stp d14, d15, [x9, #192]\n"

extern "C" __attribute__((naked, noinline)) std::uintptr_t FixtureAbiTarget(
        std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t) {
    __asm__ volatile(
        "adrp x9, _FixtureAbiTargetSnapshot@PAGE\n"
        "add x9, x9, _FixtureAbiTargetSnapshot@PAGEOFF\n"
        ABI_RECORD
        "adrp x9, _FixtureAbiTargetCalls@PAGE\n"
        "add x9, x9, _FixtureAbiTargetCalls@PAGEOFF\n"
        "ldr w10, [x9]\n" "add w10, w10, #1\n" "str w10, [x9]\n"
        "mov x0, #0x7a5b\n" "ret\n");
}
extern "C" __attribute__((used, noinline)) std::uintptr_t FixtureAbiRoute(const Frame *frame) noexcept {
    ++routed;
    observed = *frame;
    return reinterpret_cast<std::uintptr_t>(&FixtureAbiTarget);
}
extern "C" __attribute__((naked, noinline)) std::uintptr_t FixtureAbiFastEntry(
        std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t) {
    OPENGATE_SPEED_EDITOR_NATIVE_FAST_FRAME(FixtureAbiFastPass, FixtureAbiRoute)
}
extern "C" __attribute__((naked, noinline)) std::uintptr_t FixtureAbiAlwaysEntry(
        std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t) {
    OPENGATE_SPEED_EDITOR_NATIVE_FRAME(FixtureAbiRoute)
}

// Preserve the test caller's own ABI state, seed every integer/vector
// callee-saved register, then record the returned state before restoring it.
#define ABI_CALLER(name, entry) \
extern "C" void name##Return(); \
extern "C" __attribute__((naked, noinline)) void name( \
        std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, Snapshot *) { \
    __asm__ volatile( \
        "sub sp, sp, #192\n" \
        "stp x19, x20, [sp, #0]\n" "stp x21, x22, [sp, #16]\n" \
        "stp x23, x24, [sp, #32]\n" "stp x25, x26, [sp, #48]\n" \
        "stp x27, x28, [sp, #64]\n" "stp x29, x30, [sp, #80]\n" \
        "str x4, [sp, #96]\n" \
        "stp d8, d9, [sp, #112]\n" "stp d10, d11, [sp, #128]\n" \
        "stp d12, d13, [sp, #144]\n" "stp d14, d15, [sp, #160]\n" \
        "mov x19, #0x1919\n" "mov x20, #0x2020\n" \
        "mov x21, #0x2121\n" "mov x22, #0x2222\n" \
        "mov x23, #0x2323\n" "mov x24, #0x2424\n" \
        "mov x25, #0x2525\n" "mov x26, #0x2626\n" \
        "mov x27, #0x2727\n" "mov x28, #0x2828\n" "mov x29, sp\n" \
        "mov x10, #0x0808\n" "fmov d8, x10\n" \
        "mov x10, #0x0909\n" "fmov d9, x10\n" \
        "mov x10, #0x1010\n" "fmov d10, x10\n" \
        "mov x10, #0x1111\n" "fmov d11, x10\n" \
        "mov x10, #0x1212\n" "fmov d12, x10\n" \
        "mov x10, #0x1313\n" "fmov d13, x10\n" \
        "mov x10, #0x1414\n" "fmov d14, x10\n" \
        "mov x10, #0x1515\n" "fmov d15, x10\n" \
        "bl _" #entry "\n" \
        ".globl _" #name "Return\n_" #name "Return:\n" \
        "ldr x9, [sp, #96]\n" "str x0, [x9, #136]\n" \
        ABI_RECORD \
        "ldp d8, d9, [sp, #112]\n" "ldp d10, d11, [sp, #128]\n" \
        "ldp d12, d13, [sp, #144]\n" "ldp d14, d15, [sp, #160]\n" \
        "ldp x19, x20, [sp, #0]\n" "ldp x21, x22, [sp, #16]\n" \
        "ldp x23, x24, [sp, #32]\n" "ldp x25, x26, [sp, #48]\n" \
        "ldp x27, x28, [sp, #64]\n" "ldp x29, x30, [sp, #80]\n" \
        "add sp, sp, #192\n" "ret\n"); \
}
ABI_CALLER(FixtureAbiUnmatched, FixtureAbiFastEntry)
ABI_CALLER(FixtureAbiMatched, FixtureAbiFastEntry)
ABI_CALLER(FixtureAbiAlways, FixtureAbiAlwaysEntry)
#undef ABI_CALLER
#undef ABI_RECORD
#endif

int main() {
#if !defined(__aarch64__)
    std::fprintf(stderr, "native frame ABI fixture requires ARM64 execution\n");
    return 77;
#else
    int checks = 0, failures = 0;
    const char *scenario = "initialization";
    auto check = [&](bool ok, const char *message) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "FAIL [%s]: %s\n", scenario, message); }
    };
    check(FixtureAbiFastPass.initialize(reinterpret_cast<std::uintptr_t>(&FixtureAbiTarget),
        {reinterpret_cast<std::uintptr_t>(&FixtureAbiMatchedReturn)}), "publish actual target and matched return PC");
    using Caller = void (*)(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, Snapshot *);
    const std::uintptr_t preserved[]{0x1919, 0x2020, 0x2121, 0x2222, 0x2323, 0x2424, 0x2525, 0x2626, 0x2727, 0x2828};
    const std::uintptr_t vectors[]{0x0808, 0x0909, 0x1010, 0x1111, 0x1212, 0x1313, 0x1414, 0x1515};
    const struct { const char *name; Caller call; void (*returned)(); bool observes; } cases[]{
        {"unmatched fast path", FixtureAbiUnmatched, FixtureAbiUnmatchedReturn, false},
        {"matched fast path", FixtureAbiMatched, FixtureAbiMatchedReturn, true},
        {"unconditional frame", FixtureAbiAlways, FixtureAbiAlwaysReturn, true},
        {"unmatched after observation", FixtureAbiUnmatched, FixtureAbiUnmatchedReturn, false}
    };
    for (const auto &test : cases) {
        scenario = test.name;
        const auto beforeRoutes = routed, beforeTargets = FixtureAbiTargetCalls;
        const std::uintptr_t args[]{0x1122334455667788ULL, 0x8877665544332211ULL, 0x0fedcba987654321ULL, 0xfedcba9876543210ULL};
        Snapshot after{};
        test.call(args[0], args[1], args[2], args[3], &after);
        const auto &target = FixtureAbiTargetSnapshot;
        const auto link = reinterpret_cast<std::uintptr_t>(test.returned);
        check(FixtureAbiTargetCalls == beforeTargets + 1, "target called exactly once");
        check(routed == beforeRoutes + unsigned(test.observes), "router called only for observed caller");
        check(after.result == 0x7a5b, "original return value reaches caller");
        check(target.stack == after.stack && !(after.stack & 15), "target and return preserve aligned caller SP");
        check(target.frame.frame == target.stack && after.frame.frame == after.stack, "x29 survives forwarding and return");
        check(target.frame.link == link && after.frame.link == link, "original LR reaches target and returns unchanged");
        for (unsigned i = 0; i < 4; ++i) check(target.frame.arguments[i] == args[i], "target receives exact argument");
        for (unsigned i = 0; i < 10; ++i) {
            check(target.frame.preserved[i] == preserved[i], "target receives integer callee-saved register");
            check(after.frame.preserved[i] == preserved[i], "integer callee-saved register survives return");
        }
        for (unsigned i = 0; i < 8; ++i) {
            check(target.vectors[i] == vectors[i], "target receives vector callee-saved low 64 bits");
            check(after.vectors[i] == vectors[i], "vector callee-saved low 64 bits survive return");
        }
        if (test.observes) {
            for (unsigned i = 0; i < 4; ++i) check(observed.arguments[i] == args[i], "router captures exact argument");
            for (unsigned i = 0; i < 10; ++i) check(observed.preserved[i] == preserved[i], "router captures integer callee-saved register");
            check(observed.frame == target.stack && observed.link == link, "router captures original FP and LR");
        }
    }
    std::printf("native frame ABI: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
#endif
}
