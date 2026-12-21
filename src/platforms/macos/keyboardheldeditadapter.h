// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardheldjogcapture.h"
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
    QString begin(Operation operation) {
        if(active())return "A held edit is already active.";
        finishing=false;lastFailure.clear();
        if(currentWorkspacePage(resolveMainWindow())!="edit" || QApplication::activeModalWidget())return "Open the Edit timeline first.";
        namespace Native=MacSpeedEditorNativeOperation;
        const auto capability=Native::capability();if(!capability.isEmpty())return capability;
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!MacSpeedEditorOperationReader::initializedOwner(image.slide)) {
            // The original native consumer lazily creates this UI owner. Only
            // the explicit user hold may initialize it, on Resolve's GUI thread.
            static const bool getterVerified=[] {
                QByteArray code(128,Qt::Uninitialized);
                const auto &image=MacNativeImageVerification::supportedImage();
                return MacNativeImageVerification::copyMemory(image.slide+0x102bfcda0ULL,code.data(),code.size()) &&
                    QCryptographicHash::hash(code,QCryptographicHash::Sha256).toHex()=="8d69aca4e8b2e084de23deffbfcec86d87430a3e12b531f46ff33839fa6baad5";
            }();
            if(!getterVerified)return "Native keyboard edit owner is unavailable.";
            reinterpret_cast<void *(*)()>(image.slide+0x102bfcda0ULL)();
            if(!MacSpeedEditorOperationReader::initializedOwner(image.slide))return "Native keyboard edit owner could not be initialized.";
        }
        const auto jog=prepareJog?prepareJog():QString("Physical jog admission unavailable.");
        if(!jog.isEmpty())return jog;
        const auto selected=operation==Operation::Roll?Native::Operation::Roll:
            operation==Operation::TrimIn?Native::Operation::TrimIn:operation==Operation::TrimOut?Native::Operation::TrimOut:operation==Operation::AudioLevel?Native::Operation::AudioLevel:Native::Operation::Invalid;
        const auto result=session.begin(selected);
        if(!result.ok || !result.active){finish();return result.reason.isEmpty()?QString("Native edit could not begin."):result.reason;}
        KeyboardHeldJogCapture::begin();timer.start();logEvent("keyboard-held-edit.begin",{{"operation",int(operation)}});return {};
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
