// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/clipcolorpreviewcommands.h"
#include "editlanepaint.h"
#include "edittrackselection.h"
#include "nativelanehistory.h"

namespace Unbound {
// Route Edit track context menus to the document adapter and refresh their
// shared lane paint after native commands, Undo/Redo, or a page change.
class WindowsEditLaneColors final : public QObject {
  public:
    WindowsEditLaneColors(QObject *owner, ClipColorPreviewCommands &commands)
        : QObject(owner) {
        commands.setLaneContext([alive = QPointer<WindowsEditLaneColors>(this)](QWidget &origin, QPoint point) {
            return alive ? alive->resolve(origin, point) : std::nullopt;
        });
        qApp->installEventFilter(this);
        if (auto activity = NativeCommandActivity::shared())
            activity->subscribe(this, [this](const QString &) {
                if (view && view->isVisible()) refreshSoon(view);
            });
        for (auto widget : QApplication::allWidgets()) observe(widget);
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::Show || event->type() == QEvent::Resize)
            if (auto widget = qobject_cast<QWidget *>(object)) observe(widget);
        return false;
    }

  private:
    QPointer<QGraphicsView> view;
    bool pending = false;

    static QString key(const WindowsNativeEditTrackIdentity::Identity &track) {
        return track.portableId.isEmpty() ? track.databaseId : track.portableId;
    }

    static WindowsEditLanePaint *paintFor(QGraphicsView &root) {
        for (auto child : root.children())
            if (auto existing = dynamic_cast<WindowsEditLanePaint *>(child)) return existing;
        return new WindowsEditLanePaint(root);
    }

    void observe(QWidget *widget) {
        auto root = qobject_cast<QGraphicsView *>(widget);
        if (root && root->isVisible() && root->objectName() == "m_TiTimelineView") refreshSoon(root);
    }

    void refreshSoon(QGraphicsView *next) {
        view = next;
        if (pending) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            if (!view || !view->scene() || !view->isVisible()) return;
            for (const auto &row : TimelineEditLaneRows::trackOrder(*view)) {
                const auto track = WindowsNativeEditTrackIdentity::inspect(row.header);
                if (!track.model) continue;
                const auto owner = WindowsNativeTimelineIdentity::inspect(track.model);
                if (!owner.mediaPoolItem) continue;
                LaneColorMetadata record([owner] { return WindowsNativeLaneRecord::manifest(owner); }, {});
                paintFor(*view)->present(record.snapshot().value_or(LaneColorMetadata::Assignments{}));
                return;
            }
            paintFor(*view)->present({});
        });
    }

    std::optional<TimelineLaneCommands::Context> resolve(QWidget &origin, QPoint point) {
        const auto hit = TimelineEditLaneRows::hit(origin, point);
        if (!hit || !hit->view || !hit->view->scene()) return {};
        const auto clicked = WindowsNativeEditTrackIdentity::inspect(hit->lane.header);
        const auto owner = WindowsNativeTimelineIdentity::inspect(clicked.model);
        if (key(clicked).isEmpty() || !owner.mediaPoolItem || !WindowsNativeLaneRecord::manifest(owner)) return {};

        QStringList wanted{clicked.databaseId};
        for (auto child : hit->view->children()) {
            if (const auto selector = dynamic_cast<WindowsEditTrackSelection *>(child)) {
                const auto selected = selector->contextFor(hit->lane.header).keys();
                if (selected.contains(clicked.databaseId)) wanted = selected;
                break;
            }
        }
        QMap<QString, QPointer<QGraphicsObject>> targets;
        QStringList keys;
        for (const auto &row : TimelineEditLaneRows::trackOrder(*hit->view)) {
            const auto track = WindowsNativeEditTrackIdentity::inspect(row.header);
            if (!wanted.contains(track.databaseId)) continue;
            const auto trackKey = key(track);
            if (trackKey.isEmpty() || targets.contains(trackKey)) return {};
            targets.insert(trackKey, row.header);
            keys.append(trackKey);
        }
        if (!keys.contains(key(clicked)) || keys.size() != wanted.size()) return {};
        const auto root = hit->view;
        const QPointer<QGraphicsScene> scene = root->scene();
        const auto current = [root, scene, targets, owner] {
            if (!root || !root->isVisible() || !scene || root->scene() != scene) return false;
            for (auto it = targets.cbegin(); it != targets.cend(); ++it) {
                const auto track = WindowsNativeEditTrackIdentity::inspect(it.value());
                if (key(track) != it.key() || WindowsNativeTimelineIdentity::inspect(track.model).mediaPoolItem != owner.mediaPoolItem)
                    return false;
            }
            return !targets.isEmpty() && bool(owner.mediaPoolItem);
        };
        const auto paint = QPointer<WindowsEditLanePaint>(paintFor(*root));
        const auto present = [paint](const auto &assignments) { if (paint) paint->present(assignments); };
        LaneColorMetadata metadata([current, owner] {
            return current() ? WindowsNativeLaneRecord::manifest(owner) : std::nullopt;
        }, [current, owner, targets](const QByteArray &before, const QByteArray &after) {
            if (!current() || WindowsNativeLaneRecord::manifest(owner) != std::optional<QByteArray>{before})
                return false;
            const auto oldTracks = QJsonDocument::fromJson(before).object()["tracks"].toObject();
            const auto newTracks = QJsonDocument::fromJson(after).object()["tracks"].toObject();
            for (auto it = targets.cbegin(); it != targets.cend(); ++it)
                if (newTracks.contains(it.key()) && oldTracks.value(it.key()) != newTracks.value(it.key()) &&
                    !WindowsNativeEditTrackIdentity::establishPortableId(it.value(), it.key())) return false;
            return current() && WindowsNativeLaneHistory::replace(owner, before, after);
        });
        LaneTrackSelection selection;
        selection.setTrackOrder(keys);
        selection.replace(keys, key(clicked));
        return TimelineLaneCommands::Context{std::move(selection), std::move(metadata), current, present};
    }
};
} // namespace Unbound
