// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorhistory.h"
#include "nativefairlightclippreview.h"
#include "nativemediapoolcolor.h"
#include "../../core/clipcolorassignmentbackend.h"
#include "../../core/clipcolorstock.h"
#include "../../core/diagnostics.h"
#include <QSet>
#include <algorithm>

namespace Unbound {
// Exact-image candidate native document adapter. Capability is explicit; Intel,
// Windows and other Resolve images never enter these private calls.
class MacClipColorAssignmentBackend : public ClipColorAssignmentBackend {
    struct DocumentEdit { MacClipColor::Target target; Edit edit; };
  public:
    using ClipColorAssignmentBackend::ClipColorAssignmentBackend;
    Read read(QGraphicsObject *clip) override {
        try {
            QString reason;
            const auto target = MacClipColor::Target::capture(clip, &reason);
            if (!target) return {false, false, {}, {}, false, reason};
            return readTarget(*target);
        } catch (...) { return {}; }
    }
    bool commit(const QVector<Edit> &edits, const QString &label) override {
        if (edits.isEmpty() || edits.size() > 256) return false;
        try {
            QVector<DocumentEdit> resolved;
            for (const auto &edit : edits) {
                const auto target = MacClipColor::Target::capture(edit.clip);
                if (!target) return false;
                resolved.append({*target, edit});
            }
            return commitTargets(resolved, label);
        } catch (...) { return false; }
    }
    std::optional<Selection> documentSelection(QWidget *origin) override {
        if (auto pool = mediaPool.documentSelection(origin)) return pool;
        QPointer<QWidget> page;
        QPointer<QWidget> timeline;
        for (auto widget = origin; widget; widget = widget->parentWidget()) {
            if (widget->objectName()=="FL Timeline" && widget->inherits("UiFLTimelineView")) timeline=widget;
            if (widget->objectName() == "WStackPage_Audio") {
                page = widget;
                break;
            }
        }
        if (!timeline || !page) return {};
        const auto targets = MacNativeFairlightClipIdentity::selectedClips(page);
        if (!targets || targets->isEmpty()) return {};
        Selection selection;
        for (const auto &target : *targets) selection.records.append(readTarget(target));
        selection.surface=timeline;
        selection.valid=[alive=QPointer<MacClipColorAssignmentBackend>(this),page,targets=*targets] {
            if (!alive || !page || !page->isVisible()) return false;
            const auto current=MacNativeFairlightClipIdentity::selectedClips(page);
            if (!current || current->size()!=targets.size()) return false;
            return std::is_permutation(targets.cbegin(),targets.cend(),current->cbegin(),
                [](const auto &left,const auto &right) {
                    return left.model==right.model && left.id==right.id && left.weak==right.weak;
                });
        };
        selection.preview=[page,targets=*targets,valid=selection.valid](const ColorPreset *paint) {
            if (paint && !valid()) return false;
            MacNativeFairlightClipPreview::show(page,targets,paint);
            return true;
        };
        selection.apply = [page,valid=selection.valid,targets=*targets,before=selection.records](
                              const QByteArray &bytes, const QString &native, const QString &label) {
            if (!valid()) return false;
            QVector<DocumentEdit> edits;
            for (int i = 0; i < targets.size(); ++i)
                edits.append({targets.at(i), {nullptr, before.at(i), !bytes.isEmpty(), bytes, native}});
            const bool committed = commitTargets(edits, label, [page] {
                if (page) page->setProperty("openGateFairlightClipPaintRevision",
                    page->property("openGateFairlightClipPaintRevision").toULongLong() + 1);
            });
            logEvent("clip-color.fairlight.assignment", {{"clips", edits.size()}, {"committed", committed}});
            return committed;
        };
        return selection;
    }
    // The renderer and the command path resolve the same document record.
    Read readTarget(const MacClipColor::Target &target) const {
        MacClipColor::Record record(target);
        if (!record.open()) {
            const bool missing = record.backingMissing();
            return {false, false, {}, {}, missing,
                    missing ? "native-clip-record-missing" : "native-clip-record-unreadable",
                    missing ? mediaPool.inheritedPaint(target.model) : QByteArray{}};
        }
        const auto value = record.get();
        const auto native = record.nativeColor();
        return {value.valid, value.present, value.bytes, native, false, {},
                value.valid && !value.present && native.isEmpty()
                    ? mediaPool.inheritedPaint(target.model) : QByteArray{}};
    }
  private:
    MacMediaPoolColor::Commands mediaPool{this};
    static bool commitTargets(const QVector<DocumentEdit> &edits, const QString &label,
                              const std::function<void()> &refresh = {}) {
        if (edits.isEmpty() || edits.size() > 256) return false;
        auto state = std::make_shared<MacClipColor::HistoryState>();
        QSet<QObject *> models;
        QSet<int> missingRecords;
        try {
            for (const auto &resolved : edits) {
                const auto &edit = resolved.edit;
                const auto &target = resolved.target;
                if (!target.current() || models.contains(target.model.data())) return false;
                models.insert(target.model.data());
                MacClipColor::Record record(target);
                const auto value = nativeEnum(target, edit.nativeColor);
                if (!value) return false;
                MacClipColor::Value before;
                if (edit.before.available) {
                    if (!record.open()) return false;
                    before = record.get();
                    if (!(before == MacClipColor::Value{true, edit.before.present, edit.before.bytes}) ||
                        record.nativeColor() != edit.before.nativeColor) return false;
                } else {
                    if (!edit.before.needsNativeRecord || edit.nativeColor.isEmpty() || *value < 0 ||
                        !record.backingMissing()) return false;
                    missingRecords.insert(state->changes.size());
                }
                state->changes.append({target, before, {true, edit.present, edit.bytes}, *value});
            }
            const auto &history = MacClipColor::profile()->history;
            const QString historyId = "OpenGateClipPaint";
            MacNativeHistory::HistoryCompound scope(history);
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
            MacNativeHistory::HistoryAction action(history);
            if (!action.create(historyId, label, [state, refresh](MacNativeHistory::UiActUpdates &updates) noexcept {
                    state->swap(updates);
                    if (!state->failure && refresh) refresh();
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
    static std::optional<int> nativeEnum(const MacClipColor::Target &target, QString requested) {
        if (requested.isEmpty()) return -1; // Native Clear, not an inherited RGB copy.
        if (requested.startsWith("ClipColor")) requested.remove(0, 9);
        bool known = false;
        for (const auto &color : clipColorStockReferences()) known |= color.first == requested;
        if (!known || !target.current()) return {};
        // Reuse the native enum->token map rather than guessing alphabetical or
        // menu ordering. Exact-image static ABI evidence: color-history-enum-to-name.
        using Name = QString (*)(int);
        const auto name = reinterpret_cast<Name>(target.slide + MacClipColor::profile()->colorName);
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
