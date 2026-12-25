// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorprofile.h"
#include "../../core/diagnostics.h"
#include "../../core/panelancestry.h"
#include <QMetaMethod>
#include <QMetaProperty>
#include <QPointer>
#include <QSet>
#include <QWidget>

namespace Unbound::MacMediaPoolColor {
// Each native clip view supplies its own selection. Keep weak identities only,
// so a popup never writes through a stale selection or a different bin.
struct Source {
    QPointer<QObject> model;
    std::uintptr_t handle = 0;
    QString id;

    bool current() const {
        const auto &profile = MacClipColor::profile();
        if (!model || !profile || !handle || QThread::currentThread() != qApp->thread()) return false;
        using MacNativeImageVerification::copyMemory;
        std::uintptr_t object = 0, table = 0;
        quint8 flags = 1;
        if (!copyMemory(handle + 0x20, &flags, sizeof(flags)) || flags & 1 ||
            !copyMemory(handle, &object, sizeof(object)) || object != std::uintptr_t(model.data()) ||
            !copyMemory(object, &table, sizeof(table))) return false;
        const auto slide = profile->history.slide;
        return (table == slide + profile->source.video || table == slide + profile->source.audio) &&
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
        const auto slide = profile->history.slide;
        if (table != slide + profile->source.audio && table != slide + profile->source.video) return {};
        auto model = reinterpret_cast<QObject *>(object);
        Source result{model, handle, model->property("UniqueMediaPoolItemId").toString()};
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
    std::optional<Source> sourceFor(QObject *clip) const {
        if (!clip || !clip->inherits("Sm2TiMedia")) return {};
        const int index = clip->metaObject()->indexOfProperty("MediaRef");
        if (index < 0) return {};
        const auto property = clip->metaObject()->property(index);
        if (!property.isReadable()) return {};
        const auto &profile = MacClipColor::profile();
        if (!profile) return {};
        std::uintptr_t table = 0;
        if (!MacNativeImageVerification::copyMemory(std::uintptr_t(clip), &table, sizeof(table)) ||
            (table != profile->history.slide + profile->identity.model[0] &&
             table != profile->history.slide + profile->identity.model[1])) return {};
        // Sm2TiMedia serializes DbObj::HasOne through a QString output slot.
        // Its registered property type is not necessarily QString.
        QString reference;
        if (qstrcmp(property.typeName(), "DbObj::HasOne") == 0) {
            void *arguments[] = {&reference, nullptr, nullptr};
            QMetaObject::metacall(clip, QMetaObject::ReadProperty, index, arguments);
        } else if (property.userType() == QMetaType::QString) {
            reference = property.read(clip).toString();
        }
        if (reference.isEmpty()) return {};
        const auto source = knownSources.value(reference.section('|', -1));
        if (!source.current()) return {};
        return source;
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
    QHash<QString, Source> knownSources;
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
        // The native QList stores one pointer-sized weak handle per slot.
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
            std::uintptr_t handle = 0;
            if (!copyMemory(data + sizeof(header) + i * sizeof(handle), &handle, sizeof(handle))) {
                sources.clear();
                return;
            }
            const auto source = Source::capture(handle);
            if (!source || ids.contains(source->id)) {
                sources.clear();
                return;
            }
            ids.insert(source->id);
            sources.append(*source);
        }
        logEvent("clip-color.media-pool.selection", {{"clips", sources.size()}});
        for (const auto &source : sources) {
            if (knownSources.contains(source.id) && knownSources.value(source.id).model == source.model) continue;
            knownSources.insert(source.id, source);
            connect(source.model, &QObject::destroyed, this, [this, id = source.id, model = source.model.data()] {
                const auto retained = knownSources.value(id).model;
                if (!retained || retained == model) knownSources.remove(id);
            });
        }
    }
};
} // namespace Unbound::MacMediaPoolColor
