// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativeoperation.h"
#include "trackpadmoveselection.h"
#include <QTimer>

namespace Unbound {
// Owns one gesture's native continuous edit transaction and retires it on release.
// The normal jog queue remains independent of this operation.
class TrackpadContinuousOperation : public QObject {
public:
    explicit TrackpadContinuousOperation(QObject *parent):QObject(parent) {
        cleanup.setInterval(16);
        connect(&cleanup,&QTimer::timeout,this,[this]{finish();});
    }
    ~TrackpadContinuousOperation() override {finish();}
    QString move(int delta, MacSpeedEditorNativeOperation::Operation operation, const std::function<bool()> &guard={},const QVector<TimelineClipSelection::Clip> &clips={}) {
        if(finishing)return "Previous continuous edit gesture is still ending.";
        if(!session.pending()) {
            const auto owner=MacSpeedEditorNativeOperation::ensureOwner();if(!owner.isEmpty())return owner;
            if(guard && !guard())return "Selected edit point changed before the gesture began.";
            if(operation==MacSpeedEditorNativeOperation::Operation::Move)selection.capture(clips);
            const auto result=session.begin(operation);
            if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native continuous edit operation unavailable."):result.reason;}
        }
        const auto result=session.update(std::clamp(delta,-120,120)*4096,1.0);
        if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native continuous edit operation unavailable."):result.reason;}
        if(operation==MacSpeedEditorNativeOperation::Operation::Move)selection.reveal(delta);
        return {};
    }
    void configureFollow(ClipMoveFollow value){selection.configureFollow(value);}
    bool deliveringWheel()const{return selection.deliveringWheel();}
    void followMove(){if(session.pending() && !finishing)selection.reveal(0);}
    void finish() {
        cleanup.stop();
        if(!session.pending()){finishing=false;selection.clear();return;}
        const auto result=session.finish();finishing=result.active;
        if(!finishing){if(result.ok)selection.restore();else selection.clear();}
        if(finishing && !QCoreApplication::closingDown())cleanup.start();
    }
private:
    MacSpeedEditorNativeOperation::Session session;
    TrackpadMoveSelection selection;
    QTimer cleanup;
    bool finishing=false;
};
}
