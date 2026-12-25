// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandactivity.h"
#include "timelineclipselection.h"
#include <QEvent>
#include <QMouseEvent>
#include <QTimer>

namespace Unbound {
// Coalesce document/view transitions into assignment reloads. Painting checks
// scene identity only; it never scans or serializes the project each frame.
class TimelineClipColorRestore : public QObject {
  public:
    using RestoreClips = std::function<void(const QVector<TimelineClipSelection::Clip> &)>;
    TimelineClipColorRestore(QGraphicsView *view, QObject *owner, std::function<void()> reload,
                             RestoreClips restoreClips)
        : QObject(owner), root(view), reload(std::move(reload)), restoreClips(std::move(restoreClips)) {
        if (auto activity = NativeCommandActivity::shared())
            token = activity->subscribe(this, [this](const QString &) { request(); });
        observe();
        request();
    }
    ~TimelineClipColorRestore() override {
        if (auto activity = NativeCommandActivity::existing()) activity->unsubscribe(token);
    }
    void request() {
        if (pending || !root) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            if (!root || !root->isVisible()) return;
            observe();
            if (reload) reload();
        });
    }
  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::MouseMove) {
            auto mouse = static_cast<QMouseEvent *>(event);
            if (mouse->buttons().testFlag(Qt::LeftButton) && mouse->modifiers().testFlag(Qt::AltModifier))
                duplicating = true;
        } else if (event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::Drop) {
            if (duplicating || event->type() == QEvent::Drop) {
                duplicating = false;
                request();
            }
        } else if (event->type() == QEvent::Hide && object == root) {
            duplicating = false;
        } else if (event->type() == QEvent::Paint) {
            for (auto &entry : observed)
                if (entry.view && (object == entry.view || object == entry.view->viewport()) &&
                    entry.scene != entry.view->scene()) {
                    request();
                    break;
                }
        } else if (event->type() == QEvent::Show || event->type() == QEvent::LayoutRequest ||
                   event->type() == QEvent::ChildAdded || event->type() == QEvent::ChildRemoved)
            request();
        return false;
    }
  private:
    struct Observed {
        QPointer<QGraphicsView> view;
        QPointer<QGraphicsScene> scene;
        QMetaObject::Connection damage;
    };
    QPointer<QGraphicsView> root;
    QVector<Observed> observed;
    std::function<void()> reload;
    RestoreClips restoreClips;
    bool duplicating = false;
    quint64 token = 0;
    bool pending = false;
    void observe() {
        for (int i = observed.size()-1; i >= 0; --i)
            if (!observed[i].view) {
                disconnect(observed[i].damage);
                observed.removeAt(i);
            }
        for (auto view : TimelineClipSelection::views(root)) {
            bool known = false;
            for (const auto &entry : observed) known |= entry.view == view;
            if (!known) {
                observed.append({view, nullptr, {}});
                view->installEventFilter(this);
                view->viewport()->installEventFilter(this);
            }
        }
        for (auto &entry : observed) {
            if (entry.scene == entry.view->scene() && entry.damage) continue;
            disconnect(entry.damage);
            entry.scene = entry.view->scene();
            if (!entry.scene) continue;
            entry.damage = connect(entry.scene, &QGraphicsScene::changed, this,
                [this, view = entry.view, scene = entry.scene](const QList<QRectF> &regions) {
                    if (!duplicating || !view || !scene || view->scene() != scene || !restoreClips) return;
                    QSet<QGraphicsObject *> seen;
                    QVector<TimelineClipSelection::Clip> clips;
                    const auto visible = view->mapToScene(view->viewport()->rect()).boundingRect();
                    for (const auto &region : regions) {
                        const auto area = visible.intersected(region);
                        if (area.isEmpty()) continue;
                        for (auto item : scene->items(area)) {
                            auto clip = TimelineClipSelection::container(item);
                            if (!clip || seen.contains(clip)) continue;
                            seen.insert(clip);
                            clips.append({view, clip});
                        }
                    }
                    if (!clips.isEmpty()) restoreClips(clips);
                });
        }
    }
};
} // namespace Unbound
