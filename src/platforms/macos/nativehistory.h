// SPDX-License-Identifier: MIT
#pragma once
#include "timelineclipidentityprobe.h"
#include <QThread>
#include <cstring>
#include <functional>

namespace Unbound::MacNativeHistory {
struct UiActUpdates;

// Own a genuine UiCustomAction through the native shared-handle protocol. This
// is the retained constructor/adoption path, not a manufactured native vtable.
class HistoryAction {
  public:
    explicit HistoryAction(std::uintptr_t slide) : slide(slide) {}
    ~HistoryAction() {
        if (control) reinterpret_cast<void (*)(void **)>(slide+0x1002adcb8ULL)(&control);
    }
    using Function = std::function<void(UiActUpdates &)>;
    bool create(const QString &internal, const QString &label, const Function &callback) {
        static_assert(sizeof(Function) == 32, "Exact-image libc++ callable ABI required");
        if (control || !callback) return false;
        using Allocate = void *(*)(std::size_t);
        void *object = reinterpret_cast<Allocate>(slide+0x108542470ULL)(0x58);
        if (!object) return false;
        using Constructor = void (*)(void *, const QString *, const QString *, const Function *);
        bool constructed = false;
        try {
            reinterpret_cast<Constructor>(slide+0x102d9ea5cULL)(object, &internal, &label, &callback);
            constructed = true;
            using MacTimelineClipIdentity::copyMemory;
            std::uintptr_t vtable = 0, candidate = 0, owner = 0;
            std::uint64_t count = 0;
            if (copyMemory(std::uintptr_t(object), &vtable, 8) && vtable == slide+0x11d3d5458ULL &&
                copyMemory(std::uintptr_t(object)+0x18, &candidate, 8) && candidate &&
                copyMemory(candidate, &owner, 8) && owner == std::uintptr_t(object) &&
                copyMemory(candidate+0x10, &count, 8) && count == 1) {
                using Retain = std::uint64_t (*)(void *, std::int64_t);
                reinterpret_cast<Retain>(slide+0x100058bc8ULL)(reinterpret_cast<void *>(candidate+0x10), 0x100000001LL);
                control = reinterpret_cast<void *>(candidate);
                return copyMemory(candidate+0x10, &count, 8) && count == 0x100000002ULL;
            }
        } catch (...) {
            reinterpret_cast<void (*)(void *)>(slide+(constructed ? 0x102dab100ULL : 0x108542368ULL))(object);
            throw;
        }
        reinterpret_cast<void (*)(void *)>(slide+0x102dab100ULL)(object);
        return false;
    }
    bool submit(void *stack) {
        using Submit = bool (*)(void *, void **);
        return control && stack && reinterpret_cast<Submit>(slide+0x103143d2cULL)(stack, &control);
    }
  private:
    Q_DISABLE_COPY(HistoryAction)
    std::uintptr_t slide;
    void *control = nullptr;
};

// Request-local native compound scope. Each metadata action and fallback change
// belongs to the same host event. Destruction aborts unless commit succeeded.
class HistoryCompound {
  public:
    explicit HistoryCompound(std::uintptr_t slide) : slide(slide) {}
    ~HistoryCompound() { finish(); }
    bool begin(const QString &internal, const QString &label) {
        if (begun || !qApp || QThread::currentThread() != qApp->thread()) return false;
        auto candidate = reinterpret_cast<void *(*)()>(slide+0x102efbde8ULL)();
        std::uintptr_t vtable = 0;
        if (std::uintptr_t(candidate) != slide+0x11dd3dd18ULL ||
            !MacTimelineClipIdentity::copyMemory(std::uintptr_t(candidate), &vtable, 8) ||
            vtable != slide+0x11d3d1ae8ULL) return false;
        stack = reinterpret_cast<QObject *>(candidate);
        if (!stack || std::uintptr_t(stack->metaObject()) != slide+0x11d3bc1c0ULL ||
            QByteArray(stack->metaObject()->className()) != "UiUndoStack") return false;
        using Constructor = void (*)(void *, void *, const QString *, const QString *, bool);
        reinterpret_cast<Constructor>(slide+0x100d9d190ULL)(storage, stack.data(), &internal, &label, false);
        begun = true;
        std::uintptr_t owner = 0, compound = 0;
        std::memcpy(&owner, storage, 8); std::memcpy(&compound, storage+8, 8);
        return owner == std::uintptr_t(candidate) && compound;
    }
    bool commit() {
        if (!begun || finished || !stack) return false;
        reinterpret_cast<void (*)(void *)>(slide+0x103149d64ULL)(storage);
        return storage[16] == 1;
    }
    void finish() noexcept {
        if (!begun || finished) return;
        finished = true;
        try { reinterpret_cast<void (*)(void *)>(slide+0x103149b4cULL)(storage); }
        catch (...) { failed = true; }
    }
    void *nativeStack() const { return begun && !finished ? stack.data() : nullptr; }
    bool failed = false;
  private:
    Q_DISABLE_COPY(HistoryCompound)
    std::uintptr_t slide;
    QPointer<QObject> stack;
    alignas(16) unsigned char storage[24]{};
    bool begun = false, finished = false;
};
} // namespace Unbound::MacNativeHistory
