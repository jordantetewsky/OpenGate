// SPDX-License-Identifier: MIT
#pragma once
#include "nativemediapoolselection.h"
#include "../../core/clipcolorassignment.h"
#include "../../core/clipcolorassignmentbackend.h"
#include "../../core/nativecommandactivity.h"
#include "../../core/panelcommandcontext.h"
#include <map>

namespace Unbound::MacMediaPoolColor {
// The default belongs to the Media Pool item. Its explicit timeline instances
// keep their own clip records and never share this metadata key.
class Record {
  public:
    using Value = MacNativeColorMetadata::Value;
    explicit Record(Source source) : source(std::move(source)) {}
    Value read() const {
        const auto metadata = locate();
        if (!metadata) return {};
        if (*metadata == empty()) return {true, false, {}};
        return MacNativeColorMetadata::get(*functions, *metadata, key, 4096,
            MacNativeImageVerification::copyMemory, [this, metadata] { return current(*metadata); });
    }
    bool write(const Value &before, const Value &after) const {
        const auto metadata = locate();
        if (!metadata || *metadata == empty()) return false;
        return MacNativeColorMetadata::replace(*functions, *metadata, key, 4096,
            MacNativeImageVerification::copyMemory, [this, metadata] { return current(*metadata); },
            before, after);
    }
    bool prepare(void *stack) const {
        if (!source.current() || !stack || !types || !types->prepareMetadataWrite) return false;
        const auto metadata = locate();
        if (!metadata) return false;
        if (*metadata != empty()) return true;
        struct Range { const std::uintptr_t *begin, *end, *capacity; };
        const Range items{&source.handle, &source.handle + 1, &source.handle + 1};
        const std::map<QString, QString> fields;
        using Submit = bool (*)(void *, const Range *, const void *);
        if (!reinterpret_cast<Submit>(types->slide + types->prepareMetadataWrite)(stack, &items, &fields))
            return false;
        const auto prepared = locate();
        return prepared && *prepared != empty();
    }

  private:
    static constexpr char key[] = "com.cinewaltz.opengate.source-paint.v1";
    Source source;
    const std::optional<MacNativeColorDocumentTypes::Types> types = MacNativeColorDocumentTypes::resolve();
    const std::optional<MacNativeColorMetadata::Functions> functions =
        types ? thirdPartyMetadata(*types) : std::nullopt;
    std::uintptr_t empty() const {
        const auto &binding = MacClipColor::profile()->source;
        return types->slide + (source.model && source.model->inherits("Sm2MpAudioClip")
            ? binding.audioEmpty : binding.videoEmpty);
    }
    bool current(std::uintptr_t metadata) const {
        using MacNativeImageVerification::copyMemory;
        std::uintptr_t table = 0;
        return source.current() && copyMemory(metadata, &table, sizeof(table)) &&
            table == types->slide + types->metadataVtable;
    }
    std::optional<std::uintptr_t> locate() const {
        if (!functions || !source.current() || QMetaType::sizeOf(QMetaType::type("BtString")) != 56)
            return {};
        using MacNativeImageVerification::copyMemory;
        const auto &binding = MacClipColor::profile()->source;
        std::uintptr_t table = 0, accessor = 0;
        if (!copyMemory(std::uintptr_t(source.model.data()), &table, sizeof(table)) ||
            !copyMemory(table + types->metadataAccessorSlot, &accessor, sizeof(accessor)) ||
            accessor != types->slide + (table == types->slide + binding.audio ? binding.audioAccessor : binding.videoAccessor)) return {};
        using Accessor = void *(*)(void *);
        const auto metadata = std::uintptr_t(reinterpret_cast<Accessor>(accessor)(source.model.data()));
        if (!metadata || !source.current() || (metadata != empty() && !current(metadata))) return {};
        return metadata;
    }
};

class Commands : public QObject {
  public:
    explicit Commands(QObject *owner) : QObject(owner), selection(this) {}
    QByteArray inheritedPaint(QObject *clip) const {
        const auto source = Selection::sourceFor(clip);
        if (!source) return {};
        const auto value = Record(*source).read();
        return value.valid && value.present ? value.bytes : QByteArray{};
    }
    std::optional<ClipColorAssignmentBackend::Selection> documentSelection(QWidget *origin) {
        QPointer<QWidget> view = selection.viewFor(origin);
        if (!view) {
            if (PanelCommandContext::capture(origin, {"frameEditPageMediaPool",
                                                      "frameAudioPanelMediaPoolContainer"}).surface)
                logEvent("clip-color.media-pool.unavailable", {{"reason", "unrecognized-clip-view"}});
            return {};
        }
        const auto sources = selection.selected(view);
        if (sources.isEmpty()) {
            logEvent("clip-color.media-pool.unavailable", {{"reason", "selection-unavailable"}});
            return {};
        }
        ClipColorAssignmentBackend::Selection result;
        result.surface = view;
        result.sourceDefault = true;
        QVector<Record::Value> before;
        for (const auto &source : sources) {
            const auto value = Record(source).read();
            if (!value.valid) {
                logEvent("clip-color.media-pool.unavailable", {{"reason", "metadata-unavailable"}});
                return {};
            }
            before.append(value);
            const auto paint = value.present ? ClipColorAssignment::decode(value.bytes) : std::nullopt;
            result.records.append({true, value.present, value.bytes, paint ? paint->fallback : QString()});
        }
        QPointer<Commands> self = this;
        result.valid = [self, view, sources] { return self && self->selection.matches(view, sources); };
        result.apply = [valid = result.valid, sources, before](const QByteArray &bytes, const QString &,
                                                               const QString &label) {
            if (!valid() || (!bytes.isEmpty() && !ClipColorAssignment::decode(bytes))) return false;
            return commit(sources, before, {true, !bytes.isEmpty(), bytes}, label);
        };
        return result;
    }

  private:
    Selection selection;
    struct Change {
        Source source;
        Record::Value before, after;
    };
    struct History {
        QVector<Change> changes;
        int swaps = 0;
        void apply() {
            for (const auto &change : changes)
                if (!(Record(change.source).read() == change.before)) return;
            int applied = 0;
            for (auto &change : changes) {
                if (!Record(change.source).write(change.before, change.after)) {
                    while (applied > 0) {
                        const auto &prior = changes[--applied];
                        Record(prior.source).write(prior.after, prior.before);
                    }
                    return;
                }
                ++applied;
            }
            for (auto &change : changes) std::swap(change.before, change.after);
            ++swaps;
            NativeCommandActivity::shared()->completed("clip-color.media-pool");
        }
    };
    static bool commit(const QVector<Source> &sources, const QVector<Record::Value> &before,
                       const Record::Value &after, const QString &label) {
        const auto &profile = MacClipColor::profile();
        if (!profile || sources.size() != before.size()) return false;
        auto state = std::make_shared<History>();
        for (int i = 0; i < sources.size(); ++i) {
            if (!(Record(sources[i]).read() == before[i])) return false;
            if (!(before[i] == after)) state->changes.append({sources[i], before[i], after});
        }
        if (state->changes.isEmpty()) return true;
        const QString id = "OpenGateSourcePaint";
        MacNativeHistory::HistoryCompound scope(profile->history);
        if (!scope.begin(id, label)) return false;
        for (const auto &change : state->changes)
            if (!Record(change.source).prepare(scope.nativeStack())) return false;
        MacNativeHistory::HistoryAction action(profile->history);
        if (!action.create(id, label, [state](MacNativeHistory::UiActUpdates &) {
                state->apply();
            })) return false;
        const bool success = action.submit(scope.nativeStack()) && state->swaps == 1 && scope.commit();
        logEvent("clip-color.media-pool.assignment", {{"clips", sources.size()}, {"committed", success}});
        return success;
    }
};
} // namespace Unbound::MacMediaPoolColor
