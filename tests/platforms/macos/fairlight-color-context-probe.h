// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/diagnostics.h"
#include "../../../src/platforms/macos/nativefairlightclipidentity.h"
#include "../../../src/platforms/macos/nativefairlighttrackselection.h"
#include <QApplication>
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QMenu>
#include <QPointer>
#include <QTimer>
#include <functional>
#include <utility>

namespace Unbound {

// Report the menu descriptors Fairlight supplies for a timeline context click.
// The probe observes the native menu and does not alter its actions.
class FairlightColorContextProbe : public QObject {
  public:
    FairlightColorContextProbe(QObject *parent, std::function<bool()> active)
        : QObject(parent), active(std::move(active)) {
        qApp->installEventFilter(this);
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::ContextMenu) {
            const auto view = timelineView(qobject_cast<QWidget *>(object));
            if (view && active()) {
                origin = view;
                age.start();
            } else if (!origin || age.hasExpired(350)) {
                origin.clear();
            }
        } else if (event->type() == QEvent::Show && origin && !age.hasExpired(350)) {
            const auto menu = qobject_cast<QMenu *>(object);
            if (menu && active()) report(*menu);
        }
        return false;
    }

  private:
    static QWidget *timelineView(QWidget *widget) {
        QWidget *view = nullptr;
        for (; widget; widget = widget->parentWidget()) {
            if (widget->objectName() == "FL Timeline" ||
                widget->objectName() == "FL TrackControls" || widget->inherits("UiFLTimelineView"))
                view = widget;
            if (widget->objectName() == "WStackPage_Audio") return view;
        }
        return nullptr;
    }

    void report(const QMenu &menu) {
        QJsonArray colors;
        bool hit = false;
        bool hasClipColor = false;
        for (const auto action : menu.actions()) {
            if (!action->menu()) continue;
            auto label = action->text();
            label.remove('&');
            if (label.compare("Clip Color", Qt::CaseInsensitive) &&
                label.compare("Change Track Color", Qt::CaseInsensitive) &&
                label.compare("Track Color", Qt::CaseInsensitive)) continue;
            hit = true;
            hasClipColor |= !label.compare("Clip Color", Qt::CaseInsensitive);
            QJsonArray types;
            for (const auto swatch : action->menu()->actions()) {
                const auto value = swatch->data();
                if (value.isValid()) types.append(QString::fromLatin1(value.typeName()));
                if (types.size() >= 24) break;
            }
            const auto data = action->data();
            colors.append(QJsonObject{
                {"label", label}, {"action", action->objectName()},
                {"data_type", data.isValid() ? QString::fromLatin1(data.typeName()) : QString{}},
                {"swatch_data_types", types}
            });
        }
        if (!hit) return;
        QJsonObject event{
            {"surface", origin->objectName()}, {"class", origin->metaObject()->className()},
            {"menus", colors}
        };
        if (origin->objectName() == "FL TrackControls") {
            const auto tracks = MacNativeFairlightTrackSelection::read(origin);
            event.insert("track_selection_resolved", tracks.has_value());
            if (tracks) {
                QJsonArray selected;
                QJsonArray audioIndices;
                for (int index = 0; index < tracks->size(); ++index)
                {
                    const auto &row = tracks->at(index);
                    if (row.selected) selected.append(index);
                    audioIndices.append(row.audioIndex);
                }
                event.insert("track_rows", tracks->size());
                event.insert("selected_track_rows", selected);
                event.insert("audio_indices", audioIndices);
            }
        }
        if (hasClipColor) {
            auto page = origin.data();
            while (page && page->objectName() != "WStackPage_Audio") page = page->parentWidget();
            const auto targets = MacNativeFairlightClipIdentity::selectedClips(page);
            event.insert("clip_selection_resolved", targets.has_value());
            if (targets) {
                QJsonArray ids;
                for (const auto &target : *targets) ids.append(target.id);
                event.insert("clip_ids", ids);
            }
            const auto rows = [](QMenu &popup) {
                QJsonArray result;
                for (const auto action : popup.actions()) {
                    if (action->isSeparator() || !action->isVisible()) continue;
                    const auto box = popup.actionGeometry(action);
                    const auto point = popup.mapToGlobal(box.center());
                    result.append(QJsonObject{{"name", action->objectName()}, {"label", action->text()},
                                              {"enabled", action->isEnabled()},
                                              {"point", QJsonArray{point.x(), point.y()}}});
                    if (result.size() >= 48) break;
                }
                return result;
            };
            const QPointer<QMenu> parent = const_cast<QMenu *>(&menu);
            QTimer::singleShot(0, this, [parent, rows] {
                if (parent && parent->isVisible())
                    logEvent("fairlight.color.context-rows", {{"rows", rows(*parent)}});
            });
            for (auto action : menu.actions()) {
                const QPointer<QMenu> picker = action->menu();
                if (!picker || !action->text().contains("Clip Color", Qt::CaseInsensitive)) continue;
                if (picker->property("openGateFairlightPickerObserved").toBool()) continue;
                picker->setProperty("openGateFairlightPickerObserved", true);
                connect(picker, &QMenu::aboutToShow, this, [this, picker, rows] {
                    QTimer::singleShot(0, this, [picker, rows] {
                        if (picker && picker->isVisible())
                            logEvent("fairlight.color.picker-rows", {{"rows", rows(*picker)}});
                    });
                });
            }
        }
        logEvent("fairlight.color.native-context", event);
        origin.clear();
    }

    std::function<bool()> active;
    QPointer<QWidget> origin;
    QElapsedTimer age;
};

} // namespace Unbound
