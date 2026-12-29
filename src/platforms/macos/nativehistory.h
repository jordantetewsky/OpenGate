// SPDX-License-Identifier: MIT
#pragma once
#include "timelineclipidentityprobe.h"
#include <QThread>
#include <cstring>
#include <functional>

namespace Unbound::MacNativeHistory {
struct UiActUpdates;

struct Binding {
    std::uintptr_t slide, release, allocate, constructAction, actionTable, retain,
        destroyAction, deallocate, submitAction, getStack, stack, stackTable,
        stackMetaObject, begin, commit, finish;
};

inline Binding baseline(std::uintptr_t slide) {
    return {slide, 0x1002adcb8ULL, 0x108542470ULL, 0x102d9ea5cULL, 0x11d3d5458ULL,
            0x100058bc8ULL, 0x102dab100ULL, 0x108542368ULL, 0x103143d2cULL,
            0x102efbde8ULL, 0x11dd3dd18ULL, 0x11d3d1ae8ULL, 0x11d3bc1c0ULL,
            0x100d9d190ULL, 0x103149d64ULL, 0x103149b4cULL};
}

// Own a genuine UiCustomAction through the native shared-handle protocol. This
// is the retained constructor/adoption path, not a manufactured native vtable.
class HistoryAction {
  public:
    explicit HistoryAction(std::uintptr_t slide) : HistoryAction(baseline(slide)) {}
    explicit HistoryAction(Binding binding) : binding(binding) {}
    ~HistoryAction() {
        if (control) reinterpret_cast<void (*)(void **)>(binding.slide + binding.release)(&control);
    }
    using Function = std::function<void(UiActUpdates &)>;
    bool create(const QString &internal, const QString &label, const Function &callback) {
        static_assert(sizeof(Function) == 32, "Exact-image libc++ callable ABI required");
        if (control || !callback) return false;
        using Allocate = void *(*)(std::size_t);
        void *object = reinterpret_cast<Allocate>(binding.slide + binding.allocate)(0x58);
        if (!object) return false;
        using Constructor = void (*)(void *, const QString *, const QString *, const Function *);
        bool constructed = false;
        try {
            reinterpret_cast<Constructor>(binding.slide + binding.constructAction)(object, &internal, &label, &callback);
            constructed = true;
            using MacTimelineClipIdentity::copyMemory;
            std::uintptr_t vtable = 0, candidate = 0, owner = 0;
            std::uint64_t count = 0;
            if (copyMemory(std::uintptr_t(object), &vtable, 8) && vtable == binding.slide + binding.actionTable &&
                copyMemory(std::uintptr_t(object)+0x18, &candidate, 8) && candidate &&
                copyMemory(candidate, &owner, 8) && owner == std::uintptr_t(object) &&
                copyMemory(candidate+0x10, &count, 8) && count == 1) {
                using Retain = std::uint64_t (*)(void *, std::int64_t);
                reinterpret_cast<Retain>(binding.slide + binding.retain)(
                    reinterpret_cast<void *>(candidate + 0x10), 0x100000001LL);
                control = reinterpret_cast<void *>(candidate);
                return copyMemory(candidate+0x10, &count, 8) && count == 0x100000002ULL;
            }
        } catch (...) {
            reinterpret_cast<void (*)(void *)>(binding.slide +
                (constructed ? binding.destroyAction : binding.deallocate))(object);
            throw;
        }
        reinterpret_cast<void (*)(void *)>(binding.slide + binding.destroyAction)(object);
        return false;
    }
    bool submit(void *stack) {
        using Submit = bool (*)(void *, void **);
        return control && stack && reinterpret_cast<Submit>(binding.slide + binding.submitAction)(stack, &control);
    }
  private:
    Q_DISABLE_COPY(HistoryAction)
    Binding binding;
    void *control = nullptr;
};

inline QObject *verifiedStack(const Binding &binding) {
    if (!qApp || QThread::currentThread() != qApp->thread()) return nullptr;
    auto candidate = reinterpret_cast<void *(*)()>(binding.slide + binding.getStack)();
    std::uintptr_t vtable = 0;
    if (std::uintptr_t(candidate) != binding.slide + binding.stack ||
        !MacTimelineClipIdentity::copyMemory(std::uintptr_t(candidate), &vtable, 8) ||
        vtable != binding.slide + binding.stackTable) return nullptr;
    auto *stack = reinterpret_cast<QObject *>(candidate);
    if (!stack || std::uintptr_t(stack->metaObject()) != binding.slide + binding.stackMetaObject ||
        QByteArray(stack->metaObject()->className()) != "UiUndoStack") return nullptr;
    return stack;
}

// Request-local native compound scope. Each metadata action and fallback change
// belongs to the same host event. Destruction aborts unless commit succeeded.
class HistoryCompound {
  public:
    explicit HistoryCompound(std::uintptr_t slide) : HistoryCompound(baseline(slide)) {}
    explicit HistoryCompound(Binding binding) : binding(binding) {}
    ~HistoryCompound() { finish(); }
    bool begin(const QString &internal, const QString &label) {
        if (begun) return false;
        stack = verifiedStack(binding);
        if (!stack) return false;
        auto *candidate = stack.data();
        using Constructor = void (*)(void *, void *, const QString *, const QString *, bool);
        reinterpret_cast<Constructor>(binding.slide + binding.begin)(storage, stack.data(), &internal, &label, false);
        begun = true;
        std::uintptr_t owner = 0, compound = 0;
        std::memcpy(&owner, storage, 8); std::memcpy(&compound, storage+8, 8);
        return owner == std::uintptr_t(candidate) && compound;
    }
    bool commit() {
        if (!begun || finished || !stack) return false;
        reinterpret_cast<void (*)(void *)>(binding.slide + binding.commit)(storage);
        return storage[16] == 1;
    }
    void finish() noexcept {
        if (!begun || finished) return;
        finished = true;
        try { reinterpret_cast<void (*)(void *)>(binding.slide + binding.finish)(storage); }
        catch (...) { failed = true; }
    }
    void *nativeStack() const { return begun && !finished ? stack.data() : nullptr; }
    bool failed = false;
  private:
    Q_DISABLE_COPY(HistoryCompound)
    Binding binding;
    QPointer<QObject> stack;
    alignas(16) unsigned char storage[24]{};
    bool begun = false, finished = false;
};
} // namespace Unbound::MacNativeHistory
