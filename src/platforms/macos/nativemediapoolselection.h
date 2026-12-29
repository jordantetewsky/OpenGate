// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorprofile.h"
#include "../../core/diagnostics.h"
#include "../../core/panelancestry.h"
#include <QMetaMethod>
#include <QPointer>
#include <QSet>
#include <QWidget>

namespace Unbound::MacMediaPoolColor {
// Each native clip view supplies its own selection. Keep weak identities only,
// so a popup never writes through a stale selection or a different bin.
struct Source {
    struct Metadata {
        std::uintptr_t accessor = 0;
        std::uintptr_t empty = 0;
    };
    QPointer<QObject> model;
    std::uintptr_t handle = 0;
    QString id;
    Metadata metadata;

    static std::optional<Metadata> binding(std::uintptr_t table) {
        const auto &profile = MacClipColor::profile();
        if (!profile) return {};
        const auto slide = profile->history.slide;
        const auto &source = profile->source;
        if (table == slide + source.audio) return Metadata{source.audioAccessor, source.audioEmpty};
        if (table == slide + source.video) return Metadata{source.videoAccessor, source.videoEmpty};
        // A timeline in the Media Pool has the same verified owner as the
        // lane record, with a separate metadata key for its source color.
        const auto types = MacNativeColorDocumentTypes::resolve();
        if (types && table == slide + types->timelineItemVtable)
            return Metadata{types->metadataAccessor, types->emptyMetadata};
        return {};
    }

    bool current() const {
        const auto &profile = MacClipColor::profile();
        if (!model || !profile || !handle || QThread::currentThread() != qApp->thread()) return false;
        using MacNativeImageVerification::copyMemory;
        std::uintptr_t object = 0, table = 0;
        quint8 flags = 1;
        if (!copyMemory(handle + 0x20, &flags, sizeof(flags)) || flags & 1 ||
            !copyMemory(handle, &object, sizeof(object)) || object != std::uintptr_t(model.data()) ||
            !copyMemory(object, &table, sizeof(table))) return false;
        const auto native = binding(table);
        return native && native->accessor == metadata.accessor && native->empty == metadata.empty &&
            !id.isEmpty() && model->property("UniqueMediaPoolItemId").toString() == id;
    }

    static std::optional<Source> capture(std::uintptr_t handle) {
        const auto &profile = MacClipColor::profile();
        if (!profile || !handle) return {};
        using MacNativeImageVerification::copyMemory;
        std::uintptr_t object = 0, table = 0;
        quint8 flags = 1;
        if (!copyMemory(handle + 0x20, &flags, sizeof(flags)) || flags & 1 ||
            !copyMemory(handle, &object, sizeof(object)) || !object ||
            !copyMemory(object, &table, sizeof(table))) return {};
        const auto native = binding(table);
        if (!native) return {};
        auto model = reinterpret_cast<QObject *>(object);
        Source result{model, handle, model->property("UniqueMediaPoolItemId").toString(), *native};
        return result.current() ? std::optional<Source>(result) : std::nullopt;
    }
};

class Selection : public QObject {
  public:
    explicit Selection(QObject *parent) : QObject(parent) {
        qApp->installEventFilter(this);
        for (auto widget : QApplication::allWidgets()) observe(widget);
    }
    QWidget *viewFor(QWidget *origin) const {
        for (auto widget = origin; widget; widget = panelParent(widget))
            if (views.contains(widget)) return widget;
        return nullptr;
    }
    QVector<Source> selected(QWidget *view) const {
        if (!view || !view->isVisible()) return {};
        return views.value(view);
    }
    static std::optional<Source> sourceFor(QObject *clip) {
        const auto &profile = MacClipColor::profile();
        if (!profile || !clip) return {};
        const auto handle = NativeClipIdentity::mediaPoolHandle(
            MacNativeImageVerification::copyMemory, std::uintptr_t(clip),
            profile->history.slide, profile->identity);
        return Source::capture(handle);
    }
    bool matches(QWidget *view, const QVector<Source> &expected) const {
        const auto actual = selected(view);
        if (actual.isEmpty() || actual.size() != expected.size()) return false;
        for (int i = 0; i < actual.size(); ++i)
            if (actual[i].model != expected[i].model || actual[i].id != expected[i].id ||
                actual[i].handle != expected[i].handle || !actual[i].current()) return false;
        return true;
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::Show) observe(qobject_cast<QWidget *>(object));
        return false;
    }
    int qt_metacall(QMetaObject::Call call, int id, void **args) override {
        id = QObject::qt_metacall(call, id, args);
        if (id < 0 || call != QMetaObject::InvokeMetaMethod) return id;
        if (id == 0 && args && args[1]) {
            auto view = qobject_cast<QWidget *>(sender());
            if (view && views.contains(view)) capture(view, args[1]);
        }
        return id - 1;
    }

  private:
    QHash<QWidget *, QVector<Source>> views;
    void observe(QWidget *widget) {
        const auto &profile = MacClipColor::profile();
        if (!widget || !profile || views.contains(widget) || !widget->inherits("UiMp::UiMediaPoolClipView"))
            return;
        std::uintptr_t table = 0;
        if (!MacNativeImageVerification::copyMemory(std::uintptr_t(widget), &table, sizeof(table)) ||
            table != profile->history.slide + profile->source.view) return;
        const auto index = widget->metaObject()->indexOfSignal("ClipSelectionChanged(QList<BtBaseHandle>)");
        if (index < 0 || !QMetaObject::connect(widget, index, this, QObject::staticMetaObject.methodCount(),
                                              Qt::DirectConnection, nullptr)) return;
        views.insert(widget, {});
        connect(widget, &QObject::destroyed, this, [this, widget] { views.remove(widget); });
    }
    void capture(QWidget *view, const void *list) {
        auto &sources = views[view];
        sources.clear();
        using MacNativeImageVerification::copyMemory;
        struct Header { int refs, capacity, begin, end; };
        std::uintptr_t data = 0;
        Header header{};
        if (!copyMemory(std::uintptr_t(list), &data, sizeof(data)) ||
            !copyMemory(data, &header, sizeof(header)) || header.begin < 0 || header.end < header.begin ||
            header.end > header.capacity || header.capacity > 1000000 || header.end - header.begin > 256)
            return;
        QSet<QString> ids;
        for (int i = header.begin; i < header.end; ++i) {
            const auto slot = data + sizeof(header) + i * sizeof(std::uintptr_t);
            const auto handle = NativeClipIdentity::mediaPoolSelectionHandle(copyMemory, slot);
            const auto source = Source::capture(handle);
            if (!source || ids.contains(source->id)) {
                sources.clear();
                return;
            }
            ids.insert(source->id);
            sources.append(*source);
        }
        logEvent("clip-color.media-pool.selection", {{"clips", sources.size()}});
    }
};
} // namespace Unbound::MacMediaPoolColor
