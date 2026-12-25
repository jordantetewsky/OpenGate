// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QCursor>
#include <QKeyEvent>
#include <QPointer>
#include <QTimer>
#include "floatinghost.h"
namespace Unbound {
// Readiness comes from session completion, not a fixed wait before moving.
class NativePanelDrag : public QObject {
public:
    explicit NativePanelDrag(QObject *owner) : QObject(owner) {
        deadline.setSingleShot(true); deadline.setInterval(1000);
        connect(&deadline,&QTimer::timeout,this,[this] {
            cancel("host-not-ready");
        });
    }
    ~NativePanelDrag() override { if (qApp) qApp->removeEventFilter(this); }
    bool waiting() const { return !pending.isEmpty(); }
    bool waitingFor(const QString &id) const { return !pending.isEmpty() && pending==id; }
    void begin(const QString &id,const QRect &frame={},QPoint press={}) {
        originFrame=frame;
        // Toolbar launch controls may sit outside the panel. Anchor those at
        // its nearest edge rather than preserving an invisible gap to the mouse.
        originPress=frame.isValid()?QPoint(qBound(frame.left(),press.x(),frame.right()),
            qBound(frame.top(),press.y(),frame.bottom())):press;
        pending=id; ++generation; deadline.start(); released=false; qApp->installEventFilter(this);
        delete releaseWatch.data();
        releaseWatch=watchNativePointerRelease(this,[this](QPoint point,bool) { released=true; releasePoint=point; });
        logEvent("panel.header.drag.request",{{"panel",id}});
    }
    // Session invokes this before first presentation, while it still owns all
    // layout/chrome setup. Reuse the host's frame-coordinate conversion.
    void prepare(const QString &id,WorkspaceFloatingHost *host) {
        if (!waitingFor(id) || !host || !originFrame.isValid()) return;
        host->placeTearOff(originFrame.translated((released?releasePoint:QCursor::pos())-originPress));
    }
    void ready(const QString &id,WorkspaceFloatingHost *host) {
        if (id!=pending || !host) return;
        // An active host already owns its window. Start tracking before the
        // next event-loop turn drains the layout and backing-store paints.
        if (host->isVisible() && QApplication::activeWindow()==host) {
            capture(id,host);
            return;
        }
        const auto token=generation;
        QPointer<WorkspaceFloatingHost> alive(host);
        QTimer::singleShot(0,this,[this,id,alive,token] {
            if (token==generation && pending==id && alive) capture(id,alive);
        });
    }
private:
    void capture(const QString &id,QPointer<WorkspaceFloatingHost> alive) {
        prepare(id,alive);
        if (!alive || pending!=id) return;
        deadline.stop(); pending.clear(); delete releaseWatch.data(); qApp->removeEventFilter(this);
        if (QGuiApplication::applicationState()!=Qt::ApplicationActive) {
            logEvent("panel.header.drag.cancelled",{{"panel",id},{"reason","application-inactive"}}); return;
        }
        const auto pointer=released ? releasePoint : QCursor::pos();
        if (released || !QApplication::mouseButtons().testFlag(Qt::LeftButton)) {
            logEvent("panel.header.drag.completed",{{"panel",id},{"result","floated-after-release"},
                {"x",pointer.x()},{"y",pointer.y()}}); return;
        }
        if (QApplication::activeWindow()!=alive) {
            alive->raise();
            if (alive) alive->activateWindow();
        }
        if (!alive || !alive->isVisible()) return;
        alive->beginPointerDrag(pointer,true);
        logEvent("panel.header.drag.started",{{"panel",id},{"x",pointer.x()},{"y",pointer.y()}});
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        if (pending.isEmpty()) return false;
        if (event->type()==QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key()==Qt::Key_Escape) cancel("escape");
        else if (event->type()==QEvent::ApplicationDeactivate ||
            (event->type()==QEvent::ApplicationStateChange && QGuiApplication::applicationState()!=Qt::ApplicationActive)) cancel("application-inactive");
        return false;
    }
private:
    void cancel(const QString &reason) {
        logEvent("panel.header.drag.cancelled",{{"panel",pending},{"reason",reason}});
        pending.clear(); ++generation; deadline.stop(); delete releaseWatch.data();
        if (qApp) qApp->removeEventFilter(this);
    }
    QString pending; QTimer deadline; unsigned generation=0;
    QPointer<QObject> releaseWatch; QPoint releasePoint; bool released=false;
    QRect originFrame; QPoint originPress;
};
}
