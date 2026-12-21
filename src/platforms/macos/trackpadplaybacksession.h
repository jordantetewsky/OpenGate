// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QApplication>
#include <QPointer>
#include <QWidget>

namespace Unbound {
// Retains the native player controls discovered outside the gesture path.
// A confirmed playing transport is stopped before the first ordinary jog and
// its direction is restored only when the same gesture completes normally.
class TrackpadPlaybackSession : public QObject {
public:
    explicit TrackpadPlaybackSession(QObject *parent):QObject(parent){}
    void bind(QWidget *player) {
        if(player==owner && forward && stop)return;
        finish(false);owner=player;forward=nullptr;reverse=nullptr;stop=nullptr;
        for(const auto &connection:connections)disconnect(connection);connections.clear();
        if(!player)return;
        forward=uniqueButton(player,{"btnTransportPlay","btnPlayerPlay"});
        reverse=uniqueButton(player,{"btnTransportReversePlay"});
        stop=uniqueButton(player,{"btnTransportStop","btnPlayerStop"});
        for(auto *control:{forward.data(),reverse.data(),stop.data()})if(control)
            connections.append(connect(control,&QAbstractButton::pressed,this,[this]{if(!dispatching)resume=nullptr;}));
    }
    void discover() {
        QWidget *player=nullptr;
        for(auto *widget:QApplication::allWidgets())if(widget->objectName()=="widgetEditTimelinePlayer") {
            if(!widget->isVisible())continue;
            if(player){bind(nullptr);return;}player=widget;
        }
        bind(player);
    }
    void begin() {
        resume=nullptr;
        if(!owner || !owner->isVisible() || !available(stop))return;
        const bool playingForward=checked(forward),playingReverse=checked(reverse);
        if(playingForward==playingReverse)return;
        auto *direction=playingForward?forward.data():reverse.data();
        if(!available(direction))return;
        resume=direction;dispatching=true;stop->click();dispatching=false;
    }
    void cancelResume(){resume=nullptr;}
    void finish(bool restore) {
        const auto direction=resume;resume=nullptr;
        if(!restore || !direction || !owner || !owner->isVisible() || !available(direction) || checked(forward) || checked(reverse))return;
        dispatching=true;direction->click();dispatching=false;
    }
private:
    QPointer<QWidget> owner;
    QPointer<QAbstractButton> forward,reverse,stop,resume;
    QList<QMetaObject::Connection> connections;
    bool dispatching=false;
    static bool available(QAbstractButton *button){return button && button->isVisible() && button->isEnabled() && !button->signalsBlocked();}
    static bool checked(QAbstractButton *button){return available(button) && button->isCheckable() && button->isChecked();}
    static QAbstractButton *uniqueButton(QWidget *player,const QStringList &names) {
        QAbstractButton *result=nullptr;
        for(auto *candidate:player->findChildren<QAbstractButton *>())if(names.contains(candidate->objectName()) && candidate->isVisible()){
            if(result)return nullptr;result=candidate;
        }
        return result;
    }
};
}
