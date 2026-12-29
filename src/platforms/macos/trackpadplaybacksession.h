// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QApplication>
#include <QPointer>
#include <QTimer>
#include <QWidget>

namespace Unbound {
// Retains the native player controls discovered outside the gesture path.
// A confirmed playing transport is stopped before the first ordinary jog and
// its direction is restored only when the same gesture completes normally.
class TrackpadPlaybackSession : public QObject {
public:
    explicit TrackpadPlaybackSession(QObject *parent):QObject(parent){}
    static bool playing() {
        for(auto *widget:QApplication::allWidgets()) {
            if(!widget->isVisible())continue;
            const auto name=widget->objectName();
            if(name!="btnTransportPlay" && name!="btnPlayerPlay" &&
               name!="btnTransportReversePlay" && name!="btnTransportFastForward" &&
               name!="btnTransportRewind" && name!="btnTransportRecord")continue;
            const auto button=qobject_cast<QAbstractButton *>(widget);
            if(button && button->isCheckable() && button->isChecked())return true;
        }
        return false;
    }
    void bind(QWidget *player) {
        if(player==owner && forward && stop)return;
        finish(false);owner=player;forward=nullptr;reverse=nullptr;stop=nullptr;
        for(const auto &connection:connections)disconnect(connection);connections.clear();
        if(!player)return;
        forward=uniqueButton(player,{"btnTransportPlay","btnPlayerPlay"});
        reverse=uniqueButton(player,{"btnTransportReversePlay"});
        stop=uniqueButton(player,{"btnTransportStop","btnPlayerStop"});
        for(auto *control:{forward.data(),reverse.data(),stop.data()})if(control)
            connections.append(connect(control,&QAbstractButton::pressed,this,[this,control]{
                if(syntheticPress==control){syntheticPress=nullptr;return;}
                cancelResume();
            }));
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
        ++resumeGeneration;
        // A new jog can arrive before the queued resume of the preceding one.
        // Keep its original playback direction while the player is stopped.
        if(resume && !checked(forward) && !checked(reverse))return;
        resume=nullptr;
        if(!owner || !owner->isVisible() || !available(stop))return;
        const bool playingForward=checked(forward),playingReverse=checked(reverse);
        if(playingForward==playingReverse)return;
        auto *direction=playingForward?forward.data():reverse.data();
        if(!available(direction))return;
        resume=direction;activate(stop);
    }
    bool pausedForInput() const { return !resume.isNull(); }
    bool isStopControl(QObject *receiver) const { return stop && stop == receiver; }
    void cancelResume(){++resumeGeneration;resume=nullptr;}
    void finish(bool restore) {
        if(!restore){cancelResume();return;}
        if(!resume)return;
        const auto generation=++resumeGeneration;
        // Resolve can run a nested event loop inside the Play button's clicked
        // handler until playback stops. Never enter it from the jog timer.
        QTimer::singleShot(0,this,[this,generation]{
            if(generation!=resumeGeneration)return;
            const auto direction=resume;resume=nullptr;
            if(!direction || !owner || !owner->isVisible() || !available(direction) || checked(forward) || checked(reverse))return;
            activate(direction);
        });
    }
private:
    QPointer<QWidget> owner;
    QPointer<QAbstractButton> forward,reverse,stop,resume,syntheticPress;
    QList<QMetaObject::Connection> connections;
    quint64 resumeGeneration=0;
    void activate(QAbstractButton *button) {
        syntheticPress=button;
        button->click();
        // Our pressed signal consumes the marker before clicked enters Resolve.
        // A later user press inside a nested playback loop remains observable.
        if(syntheticPress==button)syntheticPress=nullptr;
    }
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
