// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QGraphicsScene>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QPointer>
#include <QTimer>
#include "nativeaudiochannelchoice.h"
#include "diagnostics.h"
namespace Unbound {
// One native selected-item menu transaction. No API mapping setter, cached menu,
// focus movement, track selection, or cursor movement is used.
class NativeAudioChannelTransaction : public QObject {
public:
    explicit NativeAudioChannelTransaction(QObject *owner):QObject(owner),deadline(this) {
        deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,this,[this]{finish("native-menu-timeout");});
    }
    ~NativeAudioChannelTransaction() override { if(qApp){finish("native-channel-owner-destroyed");qApp->removeEventFilter(this);} }
    bool start(int step) {
        auto reject=[](const QString &reason) {
            logEvent("command.audio-channel.native-rejected",{{"reason",reason}});return false;
        };
        if(active)return reject("native-channel-request-already-active");
        if(step!=-1 && step!=1)return reject("invalid-direction");
        if(QApplication::activeModalWidget() || QApplication::activePopupWidget())return reject("native-dialog-or-popup-active");
        QGraphicsView *view=nullptr;
        for(auto widget=QApplication::focusWidget();widget;widget=widget->parentWidget())
            if(widget->objectName()=="m_TiTimelineView") {view=qobject_cast<QGraphicsView *>(widget);break;}
        if(!view || !view->isVisible() || !view->scene())return reject("focused-native-timeline-scene-unavailable");
        const auto selected=view->scene()->selectedItems();
        logEvent("command.audio-channel.native-selection",{{"selected_graphics_items",selected.size()},
            {"view_class",view->metaObject()->className()},{"scene_class",view->scene()->metaObject()->className()}});
        if(selected.size()!=1)return reject("single-native-selected-item-required");
        if(!selected.front()->isVisible() || !selected.front()->isEnabled())return reject("native-selected-item-unavailable");
        scene=view->scene();item=selected.front();direction=step;active=true;issued=false;
        selectionWatch=connect(scene,&QGraphicsScene::selectionChanged,this,[this] {
            if(active && !sameSelection())finish("native-selection-changed");
        });
        root=nullptr;channelMenu=nullptr;
        qApp->installEventFilter(this);deadline.start(2000);
        // Deliver to the selected native item itself, not to an arbitrary point
        // in the viewport (which could target a different clip).
        QGraphicsSceneContextMenuEvent event(QEvent::GraphicsSceneContextMenu);
        event.setReason(QGraphicsSceneContextMenuEvent::Keyboard);
        event.setPos(item->boundingRect().center());
        event.setScenePos(item->mapToScene(event.pos()));
        event.setScreenPos(view->viewport()->mapToGlobal(view->mapFromScene(event.scenePos())));
        scene->sendEvent(item,&event);
        return true;
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(!active)return false;
        if(event->type()==QEvent::ApplicationDeactivate) {finish("application-deactivated");return false;}
        if(!sending && (event->type()==QEvent::MouseButtonPress || event->type()==QEvent::KeyPress)) {
            finish("input-changed-during-native-channel-request");return false;
        }
        if(event->type()!=QEvent::Show)return false;
        auto menu=qobject_cast<QMenu *>(object);
        if(!menu || menu->property("unboundOwnMenu").toBool())return false;
        if(channelMenu==menu) {
            QPointer<QMenu> safe=menu;
            QTimer::singleShot(0,this,[this,safe] {if(active && safe)choose(safe);});
        } else if(!root) {
            root=menu;
            QAction *entry=nullptr;
            for(auto action:menu->actions()) {
                auto title=action->text();title.remove('&');
                if(title.trimmed()=="Audio Channel" && action->menu()) {
                    if(entry){finish("ambiguous-native-audio-menu");return false;}
                    entry=action;
                }
            }
            if(!entry) {
                QTimer::singleShot(0,this,[this]{finish("selected-item-has-no-native-audio-menu");});
                return false;
            }
            root=menu;channelMenu=entry->menu();QPointer<QAction> safeEntry=entry;
            QTimer::singleShot(0,this,[this,safeEntry] {
                if(!active || !root || !safeEntry)return;
                if(!sameSelection()){finish("native-selection-changed");return;}
                root->setActiveAction(safeEntry);
                sendKey(root,Qt::Key_Right);
            });
        }
        return false;
    }
private:
    bool sameSelection() const {return scene && scene->selectedItems()==QList<QGraphicsItem *>{item};}
    void sendKey(QWidget *target,int key) {
        sending=true;
        QKeyEvent press(QEvent::KeyPress,key,Qt::NoModifier);
        QApplication::sendEvent(target,&press);
        sending=false;
    }
    void choose(QMenu *menu) {
        if(issued)return;
        if(!sameSelection()){finish("native-selection-changed");return;}
        const auto choice=NativeAudioChannelChoice::inspect(menu,direction);
        if(!choice.action){finish(choice.reason);return;}
        issued=true;menu->setActiveAction(choice.action);
        // Use native QMenu activation so exec()-return handlers as well as
        // QAction signal handlers receive the selection exactly as a user would.
        sendKey(menu,Qt::Key_Return);
        logEvent("command.audio-channel.native-choice",{{"before",choice.current},{"after",choice.target},
            {"completion","native-menu-key-delivered"},{"mapping_verified",false},{"undo_verified",false}});
        finish({});
    }
    void finish(const QString &reason) {
        if(!active)return;
        active=false;deadline.stop();qApp->removeEventFilter(this);
        disconnect(selectionWatch);
        if(!reason.isEmpty()) {
            if(channelMenu)channelMenu->close();
            if(root)root->close();
            logEvent("command.audio-channel.native-rejected",{{"reason",reason}});
        }
        scene=nullptr;item=nullptr;root=nullptr;channelMenu=nullptr;
    }
    QPointer<QGraphicsScene> scene;
    QGraphicsItem *item=nullptr; // Compared only while retained scene owns selection.
    QPointer<QMenu> root,channelMenu;
    QTimer deadline;
    QMetaObject::Connection selectionWatch;
    int direction=0;
    bool active=false,sending=false,issued=false;
};
}
