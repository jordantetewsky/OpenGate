// SPDX-License-Identifier: MIT
#pragma once
#include "nativepanelposition.h"
#include "viewport.h"
#include <QCloseEvent>
#include <QTabBar>
#include <memory>

namespace Unbound {
// Keep the native splitter index and the original scene alive while a whole
// pane is in a tool window. Closing that window returns the same widget.
class TimelinePaneFloats : public QObject {
public:
    std::function<void()> changed;
    bool active() const {return !windows.isEmpty();}
    ~TimelinePaneFloats() override {
        changed={};
        restoreAll();
    }
    QWidget *pane(QWidget *slot) const {
        for(const auto &entry:windows)
            if(entry->position.surface()==slot)return entry->position.content();
        return slot;
    }
    QWidget *slot(QWidget *pane) const {
        const auto entry=windows.value(pane);
        return entry?entry->position.surface():pane;
    }
    QRect geometry(QWidget *pane) const {
        const auto entry=windows.value(pane);
        return entry && entry->host?entry->host->geometry():QRect{};
    }
    bool detach(QSplitter *owner,QWidget *pane,QRect frame) {
        if(!owner || !pane || !frame.isValid() || !pane->isVisible())return false;
        if(const auto existing=windows.value(pane)) {
            if(!existing->host)return false;
            existing->host->move(frame.topLeft());
            keepOnDisplay(existing->host);
            return true;
        }
        if(owner->indexOf(pane)<0 || !owner->parentWidget())return false;
        const auto entry=std::make_shared<Window>();
        auto &position=entry->position;
        if(!position.acquire(pane,owner->parentWidget()).isEmpty())return false;
        auto *host=new QWidget(owner->parentWidget(),Qt::Tool);
        entry->host=host;
        host->setObjectName("openGateFloatingTimeline");
        if(owner->testAttribute(Qt::WA_DontShowOnScreen))host->setAttribute(Qt::WA_DontShowOnScreen);
        auto *bar=pane->findChild<QTabBar *>();
        host->setWindowTitle(bar?bar->tabText(bar->currentIndex()):QStringLiteral("Timeline"));
        auto *content=new QVBoxLayout(host);
        content->setContentsMargins(0,0,0,0);
        content->addWidget(pane);
        windows.insert(pane,entry);
        entry->destroyed=connect(pane,&QObject::destroyed,this,[this,pane]{
            const auto entry=windows.take(pane);
            if(!entry)return;
            if(entry->host)entry->host->deleteLater();
            if(entry->position.surface())entry->position.surface()->deleteLater();
            if(entry->position.contentParking())entry->position.contentParking()->deleteLater();
            entry->position.abandonForQuit();
        });
        position.surface()->hide();
        owner->refresh();
        host->setGeometry(frame);
        host->installEventFilter(this);
        host->show();
        pane->show();
        keepOnDisplay(host);
        if(changed)changed();
        return true;
    }
    bool dock(QWidget *pane) {
        auto entry=windows.value(pane);
        if(!entry)return true;
        auto &position=entry->position;
        auto *host=entry->host.data();
        if(!position.active() || !host || pane->parentWidget()!=host)return false;
        host->removeEventFilter(this);
        pane->setParent(position.contentParking());
        if(!position.restore()) {
            host->layout()->addWidget(pane);
            pane->show();
            host->installEventFilter(this);
            return false;
        }
        windows.remove(pane);
        disconnect(entry->destroyed);
        host->hide();
        host->deleteLater();
        if(changed)changed();
        return true;
    }
    void restoreAll() {
        for(auto *pane:windows.keys())dock(pane);
    }
    void abandonForQuit() {
        for(auto &entry:windows)entry->position.abandonForQuit();
        windows.clear();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::Move || event->type()==QEvent::Resize) {
            if(changed)changed();
        } else if(event->type()==QEvent::Close) {
            for(const auto &entry:windows)if(entry->host==object) {
                auto *pane=entry->position.content();
                static_cast<QCloseEvent *>(event)->setAccepted(pane && dock(pane));
                return true;
            }
        }
        return false;
    }
private:
    struct Window {
        NativePanelPosition position;
        QPointer<QWidget> host;
        QMetaObject::Connection destroyed;
    };
    QHash<QWidget *,std::shared_ptr<Window>> windows;
};
}
