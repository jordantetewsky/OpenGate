// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativeoperation.h"
#include <QTimer>

namespace Unbound {
// Owns one gesture's native Audio Level transaction and retires it on release.
// The normal jog queue remains independent of this operation.
class TrackpadAudioOperation : public QObject {
public:
    explicit TrackpadAudioOperation(QObject *parent):QObject(parent) {
        cleanup.setInterval(16);
        connect(&cleanup,&QTimer::timeout,this,[this]{finish();});
    }
    ~TrackpadAudioOperation() override {finish();}
    QString move(int delta) {
        if(finishing)return "Previous Audio Level gesture is still ending.";
        if(!session.pending()) {
            const auto result=session.begin(MacSpeedEditorNativeOperation::Operation::AudioLevel);
            if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native Audio Level operation unavailable."):result.reason;}
        }
        const auto result=session.update(std::clamp(delta,-120,120)*4096,1.0);
        if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native Audio Level operation unavailable."):result.reason;}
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
