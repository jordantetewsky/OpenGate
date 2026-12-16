// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorhistory.h"
#include "../../core/clipcolorassignmentbackend.h"
#include "../../core/clipcolorstock.h"
#include "../../core/diagnostics.h"
#include <QSet>

namespace Unbound {
// Exact-image candidate native document adapter. Capability is explicit; Intel,
// Windows and other Resolve images never enter these private calls.
class MacClipColorAssignmentBackend : public ClipColorAssignmentBackend {
  public:
    using ClipColorAssignmentBackend::ClipColorAssignmentBackend;
    Read read(QGraphicsObject *clip) override {
        try {
            QString reason;
            const auto target = MacClipColor::Target::capture(clip, &reason);
            if (!target) return {false, false, {}, {}, false, reason};
            MacClipColor::Record record(*target);
            if (!record.open()) {
                const bool missing = record.backingMissing();
                return {false, false, {}, {}, missing,
                        missing ? "native-clip-record-missing" : "native-clip-record-unreadable"};
            }
            const auto value = record.get();
            return {value.valid, value.present, value.bytes, record.nativeColor()};
        } catch (...) { return {}; }
    }
    bool commit(const QVector<Edit> &edits, const QString &label) override {
        if (edits.isEmpty() || edits.size() > 256) return false;
        auto state = std::make_shared<MacClipColor::HistoryState>();
        QSet<QObject *> models;
        QSet<int> missingRecords;
        try {
            for (const auto &edit : edits) {
                const auto target = MacClipColor::Target::capture(edit.clip);
                if (!target || models.contains(target->model.data())) return false;
                models.insert(target->model.data());
                MacClipColor::Record record(*target);
                const auto value = nativeEnum(*target, edit.nativeColor);
                if (!value) return false;
                MacClipColor::Value before;
                if (edit.before.available) {
                    if (!record.open()) return false;
                    before = record.get();
                    if (!(before == MacClipColor::Value{true, edit.before.present, edit.before.bytes}) ||
                        record.nativeColor() != edit.before.nativeColor) return false;
                } else {
                    if (!edit.before.needsNativeRecord || !edit.present || *value < 0 ||
                        !record.backingMissing()) return false;
                    missingRecords.insert(state->changes.size());
                }
                state->changes.append({*target, before, {true, edit.present, edit.bytes}, *value});
            }
            const auto slide = state->changes.front().target.slide;
            const QString historyId = "OpenGateClipPaint";
            MacNativeHistory::HistoryCompound scope(slide);
            if (!scope.begin(historyId, label)) return false;
            // Native creates its record inside this compound. Register metadata
            // afterward so Undo erases paint before native can remove the record,
            // and Redo restores the native record before writing paint again.
            for (int i = 0; i < state->changes.size(); ++i) {
                if (!missingRecords.contains(i)) continue;
                auto &change = state->changes[i];
                if (!MacClipColor::applyStockColor(scope.nativeStack(), change.target, change.color)) {
                    logEvent("clip-color.native-record.rejected", {{"reason", "native-fallback-rejected"}});
                    return false;
                }
                MacClipColor::Record record(change.target);
                if (!record.open()) {
                    logEvent("clip-color.native-record.rejected", {{"reason", "native-record-still-unavailable"}});
                    return false;
                }
                const auto before = record.get();
                if (!before.valid || before.present ||
                    nativeEnum(change.target, record.nativeColor()) != change.color) {
                    logEvent("clip-color.native-record.rejected", {{"reason", "native-record-readback-mismatch"}});
                    return false;
                }
                change.expected = before;
            }
            MacNativeHistory::HistoryAction action(slide);
            if (!action.create(historyId, label, [state](MacNativeHistory::UiActUpdates &updates) noexcept {
                    state->swap(updates);
                })) return false;
            bool good = action.submit(scope.nativeStack()) && !state->failure && state->swaps == 1;
            for (int i = 0; i < state->changes.size(); ++i) {
                if (!good) break;
                if (missingRecords.contains(i)) continue;
                const auto &change = state->changes[i];
                good = MacClipColor::applyStockColor(scope.nativeStack(), change.target, change.color) && !state->failure;
            }
            good = good && scope.commit();
            scope.finish();
            const bool committed = good && !scope.failed && !state->failure;
            if (!missingRecords.isEmpty())
                logEvent("clip-color.native-record.result", {{"clip_count", missingRecords.size()},
                                                             {"committed", committed}});
            return committed;
        } catch (...) { return false; }
    }
  private:
    static std::optional<int> nativeEnum(const MacClipColor::Target &target, QString requested) {
        if (requested.isEmpty()) return -1; // Native Clear, not an inherited RGB copy.
        if (requested.startsWith("ClipColor")) requested.remove(0, 9);
        bool known = false;
        for (const auto &color : clipColorStockReferences()) known |= color.first == requested;
        if (!known || !target.current()) return {};
        // Reuse the native enum->token map rather than guessing alphabetical or
        // menu ordering. Exact-image static ABI evidence: color-history-enum-to-name.
        using Name = QString (*)(int);
        const auto name = reinterpret_cast<Name>(target.slide+0x100520014ULL);
        std::optional<int> found;
        for (int i = 0; i < 16; ++i) {
            auto token = name(i);
            if (token.startsWith("ClipColor")) token.remove(0, 9);
            if (token == requested) {
                if (found) return {};
                found = i;
            }
        }
        return target.current() ? found : std::optional<int>{};
    }
};
} // namespace Unbound
