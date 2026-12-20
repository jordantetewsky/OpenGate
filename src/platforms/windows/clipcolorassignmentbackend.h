// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/clipcolorassignmentbackend.h"
#include "../../core/clipcolorstock.h"
#include "../../core/nativecommandactivity.h"
#include "nativefairlightclipidentity.h"
#include "nativehistorytransaction.h"
#include <algorithm>
#include <memory>
#include <utility>

namespace Unbound {
// Shared clip commands use this adapter for a single Resolve Undo event
// containing the per-clip paint and its native stock fallback.
class WindowsClipColorAssignmentBackend final : public ClipColorAssignmentBackend {
  public:
    using ClipColorAssignmentBackend::ClipColorAssignmentBackend;

    Read read(QGraphicsObject *clip) override {
        const auto target = WindowsNativeClipColorRecord::capture(clip);
        if (!target) return {false, false, {}, {}, false, "native-clip-identity-unavailable"};
        return readTarget(*target);
    }

    bool commit(const QVector<Edit> &edits, const QString &label) override {
        if (edits.isEmpty() || edits.size() > 256) return false;
        QVector<DocumentEdit> resolved;
        for (const auto &edit : edits) {
            const auto target = WindowsNativeClipColorRecord::capture(edit.clip);
            if (!target) return false;
            resolved.append({*target, edit});
        }
        return commitTargets(resolved, label);
    }

    std::optional<Selection> documentSelection(QWidget *origin) override {
        QPointer<QWidget> page;
        bool timeline = false;
        for (auto widget = origin; widget; widget = widget->parentWidget()) {
            timeline |= widget->objectName() == "FL Timeline" && widget->inherits("UiFLTimelineView");
            if (widget->objectName() == "WStackPage_Audio") {
                page = widget;
                break;
            }
        }
        if (!timeline || !page) return {};
        const auto targets = WindowsNativeFairlightClipIdentity::selectedClips(page);
        if (!targets || targets->isEmpty()) return {};

        Selection selection;
        for (const auto &target : *targets) selection.records.append(readTarget(target));
        selection.apply = [alive = QPointer<WindowsClipColorAssignmentBackend>(this), page,
                           targets = *targets, before = selection.records](
                              const QByteArray &bytes, const QString &native, const QString &label) {
            if (!alive || !page) return false;
            const auto current = WindowsNativeFairlightClipIdentity::selectedClips(page);
            if (!current || current->size() != targets.size() ||
                !std::is_permutation(targets.cbegin(), targets.cend(), current->cbegin(),
                    [](const auto &left, const auto &right) {
                        return left.model == right.model && left.id == right.id && left.weak == right.weak;
                    })) return false;
            QVector<DocumentEdit> edits;
            for (qsizetype i = 0; i < targets.size(); ++i)
                edits.append({targets.at(i), {nullptr, before.at(i), !bytes.isEmpty(), bytes, native}});
            return alive->commitTargets(edits, label);
        };
        return selection;
    }

  private:
    using Target = WindowsNativeClipColorRecord::Target;
    struct DocumentEdit { Target target; Edit edit; };

    static Read readTarget(const Target &target) {
        if (const auto saved = WindowsNativeClipColorRecord::read(target))
            return {true, !saved->bytes.isEmpty(), saved->bytes, saved->nativeColor};
        if (target.missing()) return {true, false, {}, {}, true};
        return {false, false, {}, {}, false, "native-clip-record-unavailable"};
    }

    static bool commitTargets(const QVector<DocumentEdit> &edits, const QString &label) {
        using namespace WindowsNativeHistory;
        if (edits.isEmpty() || edits.size() > 256 || !stack()) return false;
        auto state = std::make_shared<History>();
        QSet<QObject *> seen;
        for (const auto &[target, edit] : edits) {
            const auto color = stockEnum(edit.nativeColor);
            if (!target.current() || !color || !edit.before.available || seen.contains(target.model.data()) ||
                edit.bytes.size() > WindowsNativeClipColorRecord::maximumBytes || edit.bytes.contains('\0') ||
                edit.present != !edit.bytes.isEmpty()) return false;
            const auto live = WindowsNativeClipColorRecord::read(target);
            if (edit.before.needsNativeRecord ? !target.missing() :
                    (!live || live->bytes != edit.before.bytes || live->nativeColor != edit.before.nativeColor)) return false;
            seen.insert(target.model.data());
            state->changes.append({target, edit.before.bytes, edit.bytes, *color, bool(live)});
        }

        Transaction transaction;
        const QString actionId = QStringLiteral("OpenGateClipPaint");
        if (!transaction.begin(actionId, label)) return false;
        auto *const owner = stack();
        const auto stockChanges = std::exchange(state->changes, QVector<Change>{});
        for (const auto &change : stockChanges) {
            // If Resolve needs to create a blob, native Undo must remove it
            // after the custom record has been restored to its empty state.
            if (!change.hadRecord) {
                if (change.color == -1 && change.next.isEmpty()) continue;
                if (!stock(owner, change)) return false;
                const auto created = WindowsNativeClipColorRecord::read(change.target);
                if (!created || !created->bytes.isEmpty()) return false;
            }
            if (change.expected != change.next) state->changes.append(change);
        }

        if (!state->changes.isEmpty()) {
            Action action;
            if (!action.create(actionId, label, [state](UiActUpdates &updates) { state->swap(updates); }) ||
                !action.submit(owner) || state->failed || state->swaps != 1) return false;
        }
        for (const auto &change : stockChanges)
            if (change.hadRecord && !stock(owner, change)) return false;
        if (!transaction.commit()) return false;
        transaction.finish();
        if (auto activity = NativeCommandActivity::existing()) activity->completed("clip-color.native-history");
        return !state->failed;
    }

    struct Change {
        Target target;
        QByteArray expected, next;
        int color;
        bool hadRecord;
    };

    struct History {
        QVector<Change> changes;
        int swaps = 0;
        bool failed = false;

        void swap(WindowsNativeHistory::UiActUpdates &updates) noexcept {
            using namespace WindowsNativeClipColorRecord;
            if (failed) return;
            try {
                for (const auto &change : changes) {
                    const auto value = WindowsNativeClipColorRecord::read(change.target);
                    if (!value || value->bytes != change.expected) { failed = true; return; }
                }
                int applied = 0;
                for (const auto &change : changes) {
                    if (!replace(change.target, change.expected, change.next)) {
                        for (int i = applied - 1; i >= 0; --i)
                            replace(changes[i].target, changes[i].next, changes[i].expected);
                        failed = true;
                        return;
                    }
                    ++applied;
                }
                using Notify = void (*)(WindowsNativeHistory::UiActUpdates &, const quintptr *, quint32, quint32);
                const auto notify = reinterpret_cast<Notify>(WindowsNativeEditTrackIdentity::supportedImageBase() +
                                                              0x1328820);
                for (auto &change : changes) {
                    std::swap(change.expected, change.next);
                    if (change.target.current()) notify(updates, &change.target.weak, 0x04100000U, 0);
                }
                ++swaps;
                if (auto activity = NativeCommandActivity::existing()) activity->completed("clip-color.native-history");
            } catch (...) { failed = true; }
        }
    };

    static std::optional<int> stockEnum(QString requested) {
        if (requested.isEmpty()) return -1;
        if (requested.startsWith("ClipColor")) requested.remove(0, 9);
        const auto &stock = clipColorStockReferences();
        if (std::none_of(stock.cbegin(), stock.cend(), [&](const auto &entry) { return requested == entry.first; }))
            return {};
        using Name = void *(*)(void *, int);
        const auto name = reinterpret_cast<Name>(WindowsNativeEditTrackIdentity::supportedImageBase() + 0x5a28790);
        for (int i = 0; i < 16; ++i) {
            alignas(QString) std::byte result[sizeof(QString)]{};
            name(result, i);
            auto text = std::launder(reinterpret_cast<QString *>(result));
            const QString token = text->startsWith("ClipColor") ? text->mid(9) : *text;
            text->~QString();
            if (token == requested) return i;
        }
        return {};
    }

    static bool stock(QObject *owner, const Change &change) {
        if (!owner || !change.target.current()) return false;
        struct Range { const quintptr *begin, *end, *capacity; };
        const auto handle = change.target.weak;
        const Range targets{&handle, &handle + 1, &handle + 1};
        using Submit = bool (*)(QObject *, const Range &, int);
        const auto base = WindowsNativeEditTrackIdentity::supportedImageBase();
        return reinterpret_cast<Submit>(base + 0x2512b40)(owner, targets, change.color);
    }
};
} // namespace Unbound
