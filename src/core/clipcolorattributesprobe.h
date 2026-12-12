// SPDX-License-Identifier: MIT
#pragma once
#include "clipcolorassignmentbackend.h"
#include "diagnostics.h"
#include "timelineclipselection.h"
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QJsonArray>
#include <QTimer>
#include <optional>
#include <utility>

namespace Unbound {
// Observe the native attribute dialog and destination records. Never intercept
// input, replay attributes, publish clipboard contents or write project state.
class ClipColorAttributesProbe : public QObject {
  public:
    using Backend = std::function<ClipColorAssignmentBackend *()>;
    ClipColorAttributesProbe(QObject *owner, Backend backend)
        : QObject(owner), backend(std::move(backend)) {
        rememberTimeline(QApplication::focusWidget());
        connect(qApp, &QApplication::focusChanged, this,
                [this](QWidget *, QWidget *next) { rememberTimeline(next); });
        qApp->installEventFilter(this);
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() != QEvent::Show || !timeline || !timeline->isVisible())
            return false;
        auto dialog = qobject_cast<QDialog *>(object);
        if (!dialog || !dialog->inherits("UiTiAttributesDialogImp") ||
            dialog->objectName() != "UiTiAttributesDialog" || observations.value(dialog))
            return false;
        QPointer<ClipColorAssignmentBackend> document = backend();
        if (!document || !document->isActive())
            return false;
        const auto selection = TimelineClipSelection::selected(timeline);
        if (selection.isEmpty() || selection.size() > 32)
            return false;

        QVector<Snapshot> before;
        for (const auto &clip : selection)
            before.append({clip.object, document->read(clip.object)});
        if (!observations.contains(dialog))
            watch(dialog);
        observations[dialog] = Observation{document, std::move(before)};
        return false;
    }

  private:
    struct Snapshot {
        QPointer<QGraphicsObject> clip;
        ClipColorAssignmentBackend::Read value;
    };
    struct Observation {
        QPointer<ClipColorAssignmentBackend> document;
        QVector<Snapshot> before;
    };
    Backend backend;
    QPointer<QGraphicsView> timeline;
    QHash<QDialog *, std::optional<Observation>> observations;

    void watch(QDialog *dialog) {
        connect(dialog, &QObject::destroyed, this, [this, dialog] { observations.remove(dialog); });
        connect(dialog, &QDialog::finished, this, [this, dialog](int result) {
            const auto observation = std::exchange(observations[dialog], std::nullopt);
            if (!observation) return;
            const bool accepted = result == QDialog::Accepted;
            QJsonValue checked;
            for (auto box : dialog->findChildren<QCheckBox *>()) {
                auto label = box->text();
                label.remove('&');
                if (label.trimmed().compare("Clip Color", Qt::CaseInsensitive) == 0) {
                    checked = box->isChecked();
                    break;
                }
            }
            QTimer::singleShot(0, this, [document = observation->document,
                                      before = observation->before, accepted, checked] {
                if (!document || !document->isActive()) return;
                QJsonArray destinations;
                for (const auto &snapshot : before) {
                    if (!snapshot.clip) {
                        destinations.append(QJsonObject{{"still_available", false}});
                        continue;
                    }
                    const auto after = document->read(snapshot.clip);
                    destinations.append(QJsonObject{
                        {"available_before", snapshot.value.available},
                        {"available_after", after.available},
                        {"custom_before", snapshot.value.present},
                        {"custom_after", after.present},
                        {"custom_bytes_unchanged", snapshot.value.bytes == after.bytes},
                        {"native_color_before", snapshot.value.nativeColor},
                        {"native_color_after", after.nativeColor}});
                }
                logEvent("clip-color.attributes.observed", {{"accepted", accepted},
                    {"clip_color_checked", checked}, {"destinations", destinations}, {"project_writes", false}});
            });
        });
    }

    void rememberTimeline(QWidget *widget) {
        for (auto current = widget; current; current = current->parentWidget())
            if (current->objectName() == "m_TiTimelineView") {
                timeline = qobject_cast<QGraphicsView *>(current);
                return;
            }
    }
};
} // namespace Unbound
