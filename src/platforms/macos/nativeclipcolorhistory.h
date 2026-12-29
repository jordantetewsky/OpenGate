// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorrecord.h"
#include "nativehistory.h"
#include "../../core/nativecommandactivity.h"
#include <atomic>
#include <memory>

namespace Unbound::MacClipColor {
using MacNativeHistory::UiActUpdates;
struct Change { Target target; Value expected, next; int color = -1; };
// Native history owns this callable and its before/after records. There is no
// plugin Undo stack, view pointer, menu request TTL or project-title predicate.
// The native void-callback failure limitation remains an explicit release gate.
struct HistoryState {
    QVector<Change> changes;
    std::atomic<int> failure{0}, swaps{0};
    void swap(UiActUpdates &updates) noexcept {
        if (failure) return;
        try {
            for (const auto &change : changes) {
                Record record(change.target);
                if (!record.open() || !(record.get() == change.expected)) { failure = 1; return; }
            }
            int applied = 0;
            for (auto &change : changes) {
                Record record(change.target);
                if (!record.open() || !record.assign(change.next, change.expected)) {
                    // Best-effort explicit rollback is observable as failure;
                    // native callback success is never claimed as rollback proof.
                    failure = 2;
                    for (int i = applied-1; i >= 0; --i) {
                        Record previous(changes[i].target);
                        if (!previous.open() || !previous.assign(changes[i].expected, changes[i].next)) failure = 3;
                    }
                    return;
                }
                ++applied;
            }
            for (auto &change : changes) {
                const auto weak = change.target.weak;
                using Update = void (*)(UiActUpdates *, const void *, quint32, quint32);
                reinterpret_cast<Update>(change.target.slide + profile()->notify)(&updates, &weak, 0x04100000U, 0);
                reinterpret_cast<void (*)(QObject *)>(change.target.slide + profile()->refresh)(change.target.model.data());
                std::swap(change.expected, change.next);
            }
            ++swaps;
            if (auto activity = NativeCommandActivity::existing()) activity->completed("clip-color.native-history");
        } catch (...) { failure = 4; }
    }
};

inline bool applyStockColor(void *stack, const Target &target, int value) {
    if (!stack || !target.current() || value < -1 || value > 15) return false;
    const auto weak = target.weak;
    struct Vector { const void *begin, *end, *capacity; } selected{&weak, &weak+1, &weak+1};
    using Command = bool (*)(void *, const void *, int);
    return reinterpret_cast<Command>(target.slide + profile()->setColor)(stack, &selected, value);
}
} // namespace Unbound::MacClipColor
