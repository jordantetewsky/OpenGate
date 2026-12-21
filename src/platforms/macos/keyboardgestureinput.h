// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardheldeditadapter.h"
#include "../../core/keyboarddoubletap.h"
#include "../../core/keyboarddoubletapprofiles.h"
#include "../../core/keyboardheldeditprofiles.h"
#include "../../core/nativecommanddescriptors.h"
#include "../../core/nativecommanddispatch.h"
#include <QApplication>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QPointer>
#include <QScopedValueRollback>
#include <QTimer>
#include <chrono>

namespace Unbound {
// The only keyboard event filter for opt-in Double Tap and Hold + Jog. Native
// shortcuts are delayed exclusively for explicitly mapped double-tap keys;
// ordinary keys and unassigned editing chords retain normal Qt delivery.
class KeyboardGestureInput : public QObject {
public:
    using Profile=std::function<QString()>;
    std::function<QJsonObject()> nativeHeldBindings,nativeSpeedEditorActions;
    std::function<bool(QString)> invokeNativeSpeedEditorAction;
    std::function<bool()> trackpadEditing;
    std::function<QKeySequence()> nativeEditClipToggleShortcut;
    KeyboardGestureInput(Profile profile,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,
                         KeyboardHeldEditAdapter &adapter,QObject *parent)
        :QObject(parent),profile(std::move(profile)),doubles(doubles),holds(holds),adapter(adapter) {
        timer.setInterval(10);timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,[this]{deliver(tap.tick(now()));if(!tap.awaiting())timer.stop();});
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState state){if(state!=Qt::ApplicationActive)cancel();else refresh();});
        connect(qApp,&QApplication::focusChanged,this,[this](QWidget *,QWidget *){if(!replaying && !eligible())cancel();});
        qApp->installEventFilter(this);QTimer::singleShot(0,this,[this]{refresh();});
    }
    ~KeyboardGestureInput() override {if(qApp)qApp->removeEventFilter(this);cancel();}
    void refresh(bool force=true) {
        const auto next=profile?profile():QString();
        const auto native=nativeHeldBindings?nativeHeldBindings():QJsonObject{};
        const auto actions=nativeSpeedEditorActions?nativeSpeedEditorActions():QJsonObject{};
        if(!force && next==preset && native==nativeBindings && actions==nativeActions)return;
        nativeBindings=native;nativeActions=actions;
        cancel();preset=next;tap=KeyboardDoubleTap(doubles.intervalMs(preset)/1000.0);doubleBindings=doubles.assignments(preset);doubleKeyTiming=doubles.keyIntervals(preset);holdBindings=holds.assignments(preset);
        for(auto it=nativeBindings.begin();it!=nativeBindings.end();++it)holdBindings[it.key()]=it.value();
        QSet<QString> ids;
        for(const auto &entry:doubleBindings)ids.insert(entry.toObject()["command"].toString());
        for(const auto &entry:holdBindings)for(const auto &chord:entry.toObject()["chords"].toObject())ids.insert(chord.toObject()["command"].toString());
        ids.remove(QString());descriptors.clear();holdNativeAvailable=!holdBindings.isEmpty() && MacSpeedEditorNativeOperation::capability().isEmpty();
        if(!ids.isEmpty() && qApp->applicationState()==Qt::ApplicationActive)descriptors=NativeCommandDescriptors{}.capture(ids).commands;
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        if(replaying || (doubleBindings.isEmpty() && holdBindings.isEmpty() && nativeActions.isEmpty()))return false;
        const auto type=event->type();
        if(type!=QEvent::ShortcutOverride && type!=QEvent::KeyPress && type!=QEvent::KeyRelease)return false;
        if(!eligible() || (profile && profile()!=preset)){cancel();return false;}
        auto *keyEvent=static_cast<QKeyEvent *>(event);
        if(!keyEvent->key() || keyEvent->key()==Qt::Key_unknown)return false;
        auto key=std::uint32_t(keyEvent->key()|int(keyEvent->modifiers()));
        const auto physical=keyEvent->key();
        if(type==QEvent::KeyRelease)key=heldKeys.value(physical,tapKeys.value(physical,key));
        const QKeySequence sequence{int(key)};const auto name=sequence.toString(QKeySequence::PortableText);
        if(name.isEmpty())return false;
        const auto speedEditorAction=nativeActions.value(name).toString();
        if(type==QEvent::KeyRelease && nativeActionKeys.remove(physical))return true;
        if(!speedEditorAction.isEmpty() && invokeNativeSpeedEditorAction && !held.active()) {
            if(type==QEvent::ShortcutOverride){event->accept();return true;}
            if(type==QEvent::KeyPress){
                if(!keyEvent->isAutoRepeat() && !nativeActionKeys.contains(physical))invokeNativeSpeedEditorAction(speedEditorAction);
                nativeActionKeys.insert(physical);return true;
            }
        }
        const auto holdBinding=KeyboardHeldEditProfiles::decodeBinding(holdBindings.value(name).toObject());
        const bool holdAssigned=holdNativeAvailable && holdBinding.operation!=KeyboardHeldEditSession::Operation::None && currentWorkspacePage(resolveMainWindow())=="edit";
        const auto assigned=doubleBindings.value(name).toObject()["command"].toString();
        const bool editingChord=(held.active() || (trackpadEditing && trackpadEditing())) && !held.owns(key) && !held.chordAssigned(key);
        const bool doubleAssigned=!editingChord && !holdAssigned && NativeCommandDispatch::supports(descriptors.value(assigned));
        if(type==QEvent::ShortcutOverride) {
            if(held.owns(key) || held.chordAssigned(key) || holdAssigned || (doubleAssigned && (!keyEvent->isAutoRepeat() || tap.interceptRepeat(key)))) {
                event->accept();return true;
            }
            return false;
        }
        if(type==QEvent::KeyRelease) {
            const auto edge=held.release(key);heldKeys.remove(physical);if(edge.consumed){heldKeys.insert(physical,key);apply(edge.effect);return true;}
            const auto result=tap.release(key,now(),keyEvent->isAutoRepeat());if(!keyEvent->isAutoRepeat())tapKeys.remove(physical);deliver(result.decision);return result.consumed;
        }
        if(holdAssigned || held.active() || held.owns(key) || held.chordAssigned(key)) {
            if(holdAssigned && tap.awaiting())deliver(tap.press(key,now(),false,false).decision);
            const auto edge=held.press(key,holdBinding,keyEvent->isAutoRepeat());
            if(edge.consumed){heldKeys.insert(physical,key);apply(edge.effect);return true;}
            if(held.active())QTimer::singleShot(0,this,[this]{adapter.reconcile();});
        }
        const auto result=tap.press(key,now(),doubleAssigned,keyEvent->isAutoRepeat(),doubleKeyTiming.value(name).toInt(0)/1000.0);
        deliver(result.decision);
        if(result.consumed)tapKeys.insert(physical,key);
        if(result.consumed && result.decision.action!=KeyboardDoubleTap::Action::Double && !keyEvent->isAutoRepeat() && !press.target) {
            press={QApplication::focusWidget(),keyEvent->key(),keyEvent->modifiers(),keyEvent->nativeScanCode(),keyEvent->nativeVirtualKey(),
                keyEvent->nativeModifiers(),keyEvent->text(),keyEvent->timestamp()};
            if(tap.awaiting() && !timer.isActive())timer.start();
        }
        return result.consumed;
    }
private:
    struct Retained {QPointer<QWidget> target;int key=0;Qt::KeyboardModifiers modifiers{};quint32 scan=0,virtualKey=0,nativeModifiers=0;QString text;ulong timestamp=0;};
    Profile profile;
    KeyboardDoubleTapProfiles &doubles;
    KeyboardHeldEditProfiles &holds;
    KeyboardHeldEditAdapter &adapter;
    QString preset;
    QJsonObject doubleBindings,doubleKeyTiming,holdBindings,nativeBindings,nativeActions;
    QSet<int> nativeActionKeys;
    QHash<QString,NativeCommandIdentity::Command> descriptors;
    QHash<int,std::uint32_t> heldKeys,tapKeys;
    NativeCommandDispatch dispatch{[]{return MacNativeImageVerification::supportedImage().valid;}};
    KeyboardDoubleTap tap;
    KeyboardHeldEditSession held;
    Retained press;
    QTimer timer;
    bool replaying=false,holdNativeAvailable=false;
    static double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
    static bool eligible() {
        if(qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget())return false;
        auto *focus=QApplication::focusWidget();if(!focus)return false;
        for(auto *widget=focus;widget;widget=widget->parentWidget()) {
            if(widget->inherits("UiActionsEditorDialogImp") || widget->objectName()=="openGateInputCustomizationPanel" ||
               qobject_cast<QLineEdit *>(widget) || qobject_cast<QTextEdit *>(widget) || qobject_cast<QPlainTextEdit *>(widget) ||
               qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QComboBox *>(widget))return false;
        }
        return resolveMainWindow()!=nullptr;
    }
    void cancel(){timer.stop();tap.cancel();press={};heldKeys.clear();tapKeys.clear();nativeActionKeys.clear();held.cancel();adapter.finish(false);}
    void execute(const QString &id) {
        const auto command=descriptors.value(id);
        if(!NativeCommandDispatch::supports(command))return;
        const auto result=dispatch.execute(command);
        const bool replayed=result.status==NativeCommandDispatch::Status::Disabled && command.nativeId=="clipToggleClipEnabled" && replayClipToggle();
        logEvent("keyboard.gesture.command",{{"command",id},{"status",NativeCommandDispatch::statusName(result.status)},{"reason",result.reason},{"native_shortcut_replayed",replayed}});
    }
    bool replayClipToggle() {
        if(!nativeEditClipToggleShortcut || !eligible() || currentWorkspacePage(resolveMainWindow())!="edit")return false;
        QPointer<QWidget> target=QApplication::focusWidget();bool timeline=false;
        for(auto *widget=target.data();widget;widget=widget->parentWidget())if(widget->inherits("UiTiSequenceView") || widget->objectName()=="frameConformTimelines"){timeline=true;break;}
        if(!timeline)return false;
        const auto sequence=nativeEditClipToggleShortcut();if(sequence.isEmpty() || sequence.count()!=1)return false;
        const int combined=sequence[0],key=combined&~int(Qt::KeyboardModifierMask);
        const auto modifiers=Qt::KeyboardModifiers(combined&int(Qt::KeyboardModifierMask));
        QScopedValueRollback<bool> replay(replaying,true);
        QKeyEvent down(QEvent::KeyPress,key,modifiers);QCoreApplication::sendEvent(target,&down);
        if(target){QKeyEvent up(QEvent::KeyRelease,key,modifiers);QCoreApplication::sendEvent(target,&up);}
        return true;
    }
    void deliver(KeyboardDoubleTap::Decision decision) {
        if(decision.action==KeyboardDoubleTap::Action::None)return;
        const auto saved=press;press={};
        if(decision.action==KeyboardDoubleTap::Action::Double) {
            const auto id=doubleBindings[QKeySequence(int(decision.key)).toString(QKeySequence::PortableText)].toObject()["command"].toString();execute(id);return;
        }
        if(!saved.target || QApplication::focusWidget()!=saved.target || !eligible())return;
        // Qt's native non-spontaneous key delivery performs shortcut override
        // and resolves the original binding in its original focus context.
        replaying=true;
        QKeyEvent down(QEvent::KeyPress,saved.key,saved.modifiers,saved.scan,saved.virtualKey,saved.nativeModifiers,saved.text,false,1);
        down.setTimestamp(saved.timestamp);QCoreApplication::sendEvent(saved.target,&down);
        if(saved.target){QKeyEvent up(QEvent::KeyRelease,saved.key,saved.modifiers,saved.scan,saved.virtualKey,saved.nativeModifiers,saved.text,false,1);QCoreApplication::sendEvent(saved.target,&up);}
        replaying=false;
    }
    void apply(const KeyboardHeldEditSession::Effect &effect) {
        using Kind=KeyboardHeldEditSession::Kind;
        switch(effect.kind) {
        case Kind::Begin:{const auto reason=adapter.begin(effect.operation);held.admit(reason.isEmpty());if(!reason.isEmpty())logEvent("keyboard-held-edit.rejected",{{"reason",reason}});break;}
        case Kind::Chord:if(adapter.active()){execute(QString::fromStdString(effect.command));adapter.reconcile();}break;
        case Kind::End:adapter.finish();break;
        default:break;
        }
    }
};
}
