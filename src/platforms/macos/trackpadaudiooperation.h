// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativeoperation.h"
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
    QString move(int delta, MacSpeedEditorNativeOperation::Operation operation, const std::function<bool()> &guard={}) {
        if(finishing)return "Previous continuous edit gesture is still ending.";
        if(!session.pending()) {
            const auto owner=MacSpeedEditorNativeOperation::ensureOwner();if(!owner.isEmpty())return owner;
            if(guard && !guard())return "Selected edit point changed before the gesture began.";
            const auto result=session.begin(operation);
            if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native continuous edit operation unavailable."):result.reason;}
        }
        const auto result=session.update(std::clamp(delta,-120,120)*4096,1.0);
        if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native continuous edit operation unavailable."):result.reason;}
        return {};
    }
    void finish() {
        cleanup.stop();
        if(!session.pending()){finishing=false;return;}
        const auto result=session.finish();finishing=result.active;
        if(finishing && !QCoreApplication::closingDown())cleanup.start();
    }
private:
    MacSpeedEditorNativeOperation::Session session;
    QTimer cleanup;
    bool finishing=false;
};
}
