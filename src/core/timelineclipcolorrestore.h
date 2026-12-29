// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandactivity.h"
#include "timelineclipselection.h"
#include <QEvent>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QTimer>

namespace Unbound {
// Coalesce document/view transitions into assignment reloads. Painting checks
// scene identity only; it never scans or serializes the project each frame.
class TimelineClipColorRestore : public QObject {
  public:
    using RestoreClips = std::function<void(const QVector<TimelineClipSelection::Clip> &)>;
    TimelineClipColorRestore(QGraphicsView *view, QObject *owner, RestoreClips restoreClips)
        : QObject(owner), root(view), restoreClips(std::move(restoreClips)) {
        continuation.setSingleShot(true);
        connect(&continuation, &QTimer::timeout, this, [this] { process(); });
        if (auto activity = NativeCommandActivity::shared())
            token = activity->subscribe(this, [this](const QString &source) {
                // Raw timeline input is also emitted for transport, navigation
                // and repeats. A command or history event can change existing
                // records without changing any scene geometry.
                const auto sources = source.split(QStringLiteral(" | "));
                for (const auto &event : sources) {
                    if (event == "native-timeline-input" || event.startsWith("shortcut:") ||
                        event.startsWith("native-shortcut:")) continue;
                    request(true);
                    return;
                }
                request();
            });
        request();
    }
    ~TimelineClipColorRestore() override {
        if (auto activity = NativeCommandActivity::existing()) activity->unsubscribe(token);
    }
    void request(bool recheck = false) {
        verifyExisting |= recheck;
        if (pending || !root) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            if (!root || !root->isVisible()) {
                verifyExisting = true;
                return;
            }
            reconcile();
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
            request(event->type() == QEvent::Show && object == root);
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
    RestoreClips restoreClips;
    using Clip = TimelineClipSelection::Clip;
    QHash<QGraphicsObject *, Clip> known;
    QVector<Clip> remaining;
    QTimer continuation;
    bool verifyExisting = false;
    bool duplicating = false;
    quint64 token = 0;
    bool pending = false;
    void reconcile() {
        const auto surfaces = TimelineClipSelection::views(root);
        observe(surfaces);
        if (verifyExisting) remaining.clear();
        QHash<QGraphicsObject *, Clip> current;
        for (auto surface : surfaces) {
            if (!surface->scene()) continue;
            for (auto item : surface->scene()->items()) {
                auto clip = TimelineClipSelection::container(item);
                if (!clip || current.contains(clip)) continue;
                const Clip target{surface, clip};
                current.insert(clip, target);
                const auto old = known.value(clip);
                if (verifyExisting || old.object != clip || old.surface != surface)
                    remaining.append(target);
            }
        }
        verifyExisting = false;
        known.swap(current);
        if (!remaining.isEmpty() && !continuation.isActive()) process();
    }
    void process() {
        if (!root || !root->isVisible()) {
            known.clear();
            remaining.clear();
            return;
        }
        QElapsedTimer budget;
        budget.start();
        do {
            const auto clip = remaining.takeLast();
            if (clip.object && clip.surface && known.value(clip.object).surface == clip.surface &&
                clip.object->scene() == clip.surface->scene())
                restoreClips({clip});
        } while (!remaining.isEmpty() && budget.nsecsElapsed() < 2000000);
        if (!remaining.isEmpty()) continuation.start(1);
    }
    void observe(const QList<QGraphicsView *> &surfaces) {
        for (int i = observed.size()-1; i >= 0; --i)
            if (!observed[i].view || !surfaces.contains(observed[i].view)) {
                if (auto view = observed[i].view.data()) {
                    view->removeEventFilter(this);
                    view->viewport()->removeEventFilter(this);
                }
                disconnect(observed[i].damage);
                observed.removeAt(i);
            }
        for (auto view : surfaces) {
            bool tracked = false;
            for (const auto &entry : observed) tracked |= entry.view == view;
            if (!tracked) {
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
