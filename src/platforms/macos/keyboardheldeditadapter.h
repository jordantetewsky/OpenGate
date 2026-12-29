// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardheldjogcapture.h"
#include "../../core/gesturespeed.h"
#include "speededitornativeoperation.h"
#include "../../core/keyboardheldeditsession.h"
#include "../../core/diagnostics.h"
#include "../../core/pagecontext.h"
#include <QTimer>

namespace Unbound {
// Bridges keyboard-owned edit transactions to the existing native operation
// Session. Physical JOG and trackpad JOG submit signed native edit increments.
class KeyboardHeldEditAdapter : public QObject {
public:
    using Operation=KeyboardHeldEditSession::Operation;
    explicit KeyboardHeldEditAdapter(std::function<QString()> prepareJog,QObject *parent):QObject(parent),prepareJog(std::move(prepareJog)) {
        timer.setInterval(12);timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,[this] {
            const auto delta=KeyboardHeldJogCapture::take();if(finishing){finish(false);return;}
            if(delta)move(delta);
            else if(session.pending())reconcile();
        });
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{finish(false);});
    }
    ~KeyboardHeldEditAdapter() override {finish(false);}
    bool active() const{return session.pending();}
    GestureSpeed::Action gestureSpeedAction() const {
        using Native=MacSpeedEditorNativeOperation::Operation;
        const auto op=session.currentOperation();
        if(op==Native::Move)return GestureSpeed::Action::Drag;
        if(op==Native::Roll || op==Native::TrimIn || op==Native::TrimOut)return GestureSpeed::Action::Jog;
        return GestureSpeed::Action::None;
    }
    QString begin(Operation operation) {
        if(active())return "A held edit is already active.";
        finishing=false;lastFailure.clear();
        if(currentWorkspacePage(resolveMainWindow())!="edit" || QApplication::activeModalWidget())return "Open the Edit timeline first.";
        namespace Native=MacSpeedEditorNativeOperation;
        const auto owner=Native::ensureOwner();if(!owner.isEmpty())return owner;
        const auto jog=prepareJog?prepareJog():QString("Physical jog admission unavailable.");
        if(!jog.isEmpty())return jog;
        const auto selected=operation==Operation::Roll?Native::Operation::Roll:
            operation==Operation::TrimIn?Native::Operation::TrimIn:operation==Operation::TrimOut?Native::Operation::TrimOut:operation==Operation::AudioLevel?Native::Operation::AudioLevel:operation==Operation::Move?Native::Operation::Move:
            operation==Operation::SlipSource?Native::Operation::SlipSource:operation==Operation::SlipDestination?Native::Operation::SlipDestination:
            operation==Operation::TransitionDuration?Native::Operation::TransitionDuration:operation==Operation::Slide?Native::Operation::Slide:Native::Operation::Invalid;
        const auto result=session.begin(selected);
        if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native edit could not begin."):result.reason;}
        if(!KeyboardHeldJogCapture::begin()){finish(false);return "Physical jog is already owned by another operation.";}
        timer.start();logEvent("keyboard-held-edit.begin",{{"operation",int(operation)}});return {};
    }
    bool move(int delta) {
        if(!active())return false;
        if(finishing)return true;
        const auto result=session.update(std::clamp(delta,-120,120)*4096,1.0);
        if(!result.ok || !result.active){logEvent("keyboard-held-edit.motion-stopped",{{"reason",result.reason}});finish();}
        return true;
    }
    void reconcile() {
        const auto result=session.reconcileNativeState();
        if(!result.active){KeyboardHeldJogCapture::end();timer.stop();finishing=false;}
        else if(!result.ok && result.reason!=lastFailure){lastFailure=result.reason;logEvent("keyboard-held-edit.reconcile",{{"reason",result.reason}});}
    }
    void finish(bool flushPending=true) {
        const auto delta=KeyboardHeldJogCapture::end();timer.stop();
        if(!active()){finishing=false;return;}
        if(flushPending && delta)session.update(delta*4096,1.0);
        const auto result=session.finish();
        if(!finishing || result.reason!=lastFailure){lastFailure=result.reason;logEvent("keyboard-held-edit.end",{{"active",result.active},{"reason",result.reason}});}
        finishing=result.active;if(finishing && !QCoreApplication::closingDown())timer.start();
    }
private:
    std::function<QString()> prepareJog;
    MacSpeedEditorNativeOperation::Session session;
    QTimer timer;
    bool finishing=false;QString lastFailure;
};
}
