// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardheldeditadapter.h"
#include "../../core/gesturespeedshortcut.h"
#include "keyboardchordinput.h"
#include "../../core/clipcolorselector.h"
#include "../../core/markerkeyhold.h"
#include "../../core/keyboarddoubletap.h"
#include "../../core/keyboardgesturecontext.h"
#include "../../core/keyboarddoubletapprofiles.h"
#include "../../core/keyboardheldeditprofiles.h"
#include "../../core/nativecommanddescriptors.h"
#include "../../core/nativecommanddispatch.h"
#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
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
    std::function<bool(int)> invokeClipColorSelector;
    MarkerKeyHold markers;
    std::function<bool()> trackpadEditing;
    std::function<QKeySequence()> nativeEditClipToggleShortcut;
    std::function<GestureSpeed::Action()> gestureSpeedAction;
    std::function<void()> cycleWheel;
    using DescriptorLoader=std::function<QHash<QString,NativeCommandIdentity::Command>(const QSet<QString> &)>;
    KeyboardGestureInput(Profile profile,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,
                         KeyboardHeldEditAdapter &adapter,QObject *parent,
                         DescriptorLoader loader=[](const QSet<QString> &ids){return NativeCommandDescriptors{}.capture(ids).commands;},
                         std::function<bool()> applicationActive=[]{return qApp->applicationState()==Qt::ApplicationActive;},KeyboardChordProfiles *chords=nullptr,
                         GestureSpeedShortcut &speedKeys=GestureSpeedShortcut::shared(),
                         NativeCommandDispatch commands=NativeCommandDispatch([]{return MacNativeImageVerification::supportedImage().valid;}))
        :QObject(parent),profile(std::move(profile)),doubles(doubles),holds(holds),adapter(adapter),speedKeys(speedKeys),
         loadDescriptors(std::move(loader)),applicationActive(std::move(applicationActive)),chordProfiles(chords),
         chordInput(this),dispatch(std::move(commands)) {
        chordInput.routes=[this](int key){return eligibleChords(key);};chordInput.valid=[this]{return eligible() && !QApplication::activePopupWidget() && (!this->profile || this->profile()==preset);};
        chordInput.replay=[this](const KeyboardChordInput::Event &edge){if(!edge.target || QApplication::focusWidget()!=edge.target)return;QScopedValueRollback<bool> guard(replayingChord,true);QScopedValueRollback<double> ts(chordTime,edge.time);QKeyEvent event(edge.type,edge.key,edge.mods,edge.scan,edge.virtualKey,edge.nativeModifiers,edge.text,edge.repeat,1);event.setTimestamp(edge.timestamp);QCoreApplication::sendEvent(edge.target,&event);};
        chordInput.execute=[this](const KeyboardChordInput::Route &route){if(tap.awaiting())deliver(tap.tick(now()+0.35));if(route.behavior=="jog"){const auto error=this->adapter.begin(KeyboardHeldEditSession::Operation(KeyboardHeldEditProfiles::operationForCommand(route.command)));if(!error.isEmpty())logEvent("keyboard.chord.jog-rejected",{{"reason",error}});}else execute(route.command);};
        chordInput.endJog=[this]{this->adapter.finish();};
        timer.setInterval(10);timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,[this]{
            // A second down can still complete a simultaneous chord. Until
            // arbitration resolves it, preserve its original physical time.
            if(tap.waitingKey() && chordInput.awaitingKey(int(tap.waitingKey())))return;
            deliver(tap.tick(now()));if(!tap.awaiting())timer.stop();
        });
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState state){if(state!=Qt::ApplicationActive)cancel();else refresh();});
        connect(qApp,&QApplication::focusChanged,this,[this](QWidget *,QWidget *next){
            if(replaying)return;
            if(!eligible())cancel();
            else if(press.target && press.target!=next)cancelTap();
            if(!replayingChord)chordInput.cancel();
        });
        qApp->installEventFilter(this);QTimer::singleShot(0,this,[this]{refresh();});
    }
    ~KeyboardGestureInput() override {if(qApp)qApp->removeEventFilter(this);cancel();}
    void refresh(bool force=true) {
        const auto next=profile?profile():QString();
        const auto native=nativeHeldBindings?nativeHeldBindings():QJsonObject{};
        const auto actions=nativeSpeedEditorActions?nativeSpeedEditorActions():QJsonObject{};
        if(!force && next==preset && native==nativeBindings && actions==nativeActions)return;
        nativeBindings=native;nativeActions=actions;
        cancel();preset=next;tap=KeyboardDoubleTap(doubles.intervalMs(preset)/1000.0);doubleBindings=doubles.assignments(preset);doubleKeyTiming=doubles.keyIntervals(preset);holdBindings=holds.assignments(preset);chordBindings=chordProfiles?chordProfiles->layer(preset).bindings:QJsonObject{};
        for(auto it=nativeBindings.begin();it!=nativeBindings.end();++it)holdBindings[it.key()]=it.value();
        QSet<QString> ids;
        for(const auto &entry:doubleBindings)ids.insert(entry.toObject()["command"].toString());
        for(const auto &entry:holdBindings)for(const auto &chord:entry.toObject()["chords"].toObject())ids.insert(chord.toObject()["command"].toString());
        chordIndex.clear();for(auto it=chordBindings.begin();it!=chordBindings.end();++it){
            const auto chord=KeyboardChord::decode(it.key());for(int key:chord.keys)chordIndex[key|chord.modifiers].append(it.key());
            for(const auto &binding:it.value().toObject()["assignments"].toObject())ids.insert(binding.toObject()["command"].toString());
        }
        ids.remove(QString());descriptors.clear();holdNativeAvailable=!holdBindings.isEmpty() && MacSpeedEditorNativeOperation::capability().isEmpty();
        if(!ids.isEmpty() && applicationActive())descriptors=loadDescriptors(ids);
    }
protected:
    bool eventFilter(QObject *receiver,QEvent *event) override {
        if(replaying || (!gestureSpeedAction && !markers.shortcut && doubleBindings.isEmpty() && holdBindings.isEmpty() && nativeActions.isEmpty() && chordBindings.isEmpty()))return false;
        const auto type=event->type();
        if(type!=QEvent::ShortcutOverride && type!=QEvent::KeyPress && type!=QEvent::KeyRelease)return false;
        auto *keyEvent=static_cast<QKeyEvent *>(event);
        if(gestureSpeedAction && !replayingChord) {
            const auto action=gestureSpeedAction();
            if((type==QEvent::KeyRelease || action!=GestureSpeed::Action::None) &&
               speedKeys.handle(*keyEvent,
                   action!=GestureSpeed::Action::None && !ClipColorSelector::inputActive() && !QApplication::activePopupWidget() &&
                   eligible(qobject_cast<QWidget *>(receiver),true)?action:GestureSpeed::Action::None,preset,cycleWheel))return true;
        }
        if(type==QEvent::KeyRelease && markers.handle(*keyEvent,{}))return true;
        if(type==QEvent::KeyRelease && nativeActionKeys.contains(keyEvent->key())) {
            if(keyEvent->isAutoRepeat())return true;
            nativeActionKeys.remove(keyEvent->key());
            ClipColorSelector::releaseHeld(keyEvent->key());
            return true;
        }
        if(ClipColorSelector::inputActive())return false;
        if(!eligible(qobject_cast<QWidget *>(receiver)) || (profile && profile()!=preset)){cancel();return false;}
        if(!keyEvent->key() || keyEvent->key()==Qt::Key_unknown)return false;
        auto key=std::uint32_t(keyEvent->key()|int(keyEvent->modifiers()));
        const auto physical=keyEvent->key();
        if(type==QEvent::KeyRelease)key=heldKeys.value(physical,tapKeys.value(physical,key));
        const QKeySequence sequence{int(key)};const auto name=sequence.toString(QKeySequence::PortableText);
        if(name.isEmpty())return false;
        const auto speedEditorAction=nativeActions.value(name).toString();
        if(!replayingChord && !chordBindings.isEmpty() && (chordInput.busy() || chordIndex.contains(int(key)))){
            const bool allow=!QApplication::activePopupWidget() && !held.active() && !held.owns(key) && !held.chordAssigned(key) && (!tap.owns(key) || tap.waitingKey()==key) && !nativeActionKeys.contains(physical) && !(trackpadEditing && trackpadEditing());
            if(chordInput.handle(QApplication::focusWidget(),keyEvent,allow)){event->accept();return true;}
        }

        if(!held.active() && !tap.owns(key) && !doubleBindings.contains(name) && !holdBindings.contains(name) &&
           speedEditorAction.isEmpty() && !(trackpadEditing && trackpadEditing()) &&
           markers.handle(*keyEvent,sequence))return true;
        if(!speedEditorAction.isEmpty() && invokeNativeSpeedEditorAction && !held.active()) {
            if(type==QEvent::ShortcutOverride){event->accept();return true;}
            if(type==QEvent::KeyPress){
                if(!keyEvent->isAutoRepeat() && !nativeActionKeys.contains(physical)) {
                    nativeActionKeys.insert(physical);
                    if(speedEditorAction=="clip-color-selector") {
                        if(invokeClipColorSelector)invokeClipColorSelector(physical);
                    } else invokeNativeSpeedEditorAction(speedEditorAction);
                }
                return true;
            }
        }
        const auto holdBinding=KeyboardHeldEditProfiles::decodeBinding(holdBindings.value(name).toObject());
        const auto operation=holdBinding.operation;
        const bool holdAssigned=(holdNativeAvailable || operation==KeyboardHeldEditSession::Operation::Zoom) &&
            operation!=KeyboardHeldEditSession::Operation::None && currentWorkspacePage(resolveMainWindow())=="edit";
        const auto assigned=doubleBindings.value(name).toObject()["command"].toString();
        const bool editingChord=(held.active() || (trackpadEditing && trackpadEditing())) && !held.owns(key) && !held.chordAssigned(key);
        const bool doubleAssigned=type!=QEvent::KeyRelease && !editingChord && !holdAssigned && doubleTapEligible(assigned);
        if(type==QEvent::ShortcutOverride) {
            if(held.owns(key) || held.chordAssigned(key) || holdAssigned || (doubleAssigned && (!keyEvent->isAutoRepeat() || tap.interceptRepeat(key)))) {
                event->accept();return true;
            }
            return false;
        }
        if(type==QEvent::KeyRelease) {
            const auto edge=held.release(key);heldKeys.remove(physical);if(edge.consumed){heldKeys.insert(physical,key);apply(edge.effect);return true;}
            const auto result=tap.release(key,chordTime>0?chordTime:now(),keyEvent->isAutoRepeat());if(!keyEvent->isAutoRepeat())tapKeys.remove(physical);deliver(result.decision);return result.consumed;
        }
        if(holdAssigned || held.active() || held.owns(key) || held.chordAssigned(key)) {
            if(holdAssigned && tap.awaiting())deliver(tap.press(key,now(),false,false).decision);
            const auto edge=held.press(key,holdBinding,keyEvent->isAutoRepeat());
            if(edge.consumed){heldKeys.insert(physical,key);apply(edge.effect);return true;}
            if(held.active())QTimer::singleShot(0,this,[this]{adapter.reconcile();});
        }
        const auto result=tap.press(key,chordTime>0?chordTime:now(),doubleAssigned,keyEvent->isAutoRepeat(),doubleKeyTiming.value(name).toInt(0)/1000.0);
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
    QList<KeyboardChordInput::Route> eligibleChords(int key)const {
        QList<KeyboardChordInput::Route> result;auto *focus=QApplication::focusWidget();
        for(const auto &id:chordIndex.value(key)){const auto row=chordBindings[id].toObject(),bindings=row["assignments"].toObject();QJsonObject selected;bool scoped=false;
            for(auto b=bindings.begin();b!=bindings.end();++b){const auto binding=b.value().toObject();const auto id=binding["command"].toString();const bool jog=binding["behavior"]=="jog";if(jog?(KeyboardHeldEditProfiles::operationForCommand(id)<=0 || currentWorkspacePage(resolveMainWindow())!="edit"):!doubleTapEligible(id))continue;
                if(!b.key().isEmpty()){const auto scope=NativeShortcutContext::describe(b.key()+".chord");if(!scope.known || !KeyboardGestureContext::allowsDoubleTap(b.key()+".chord",focus))continue;if(scoped){selected={};break;}selected=binding;scoped=true;}
                else if(!scoped)selected=binding;
            }
            if(!selected.isEmpty())result.append({KeyboardChord::decode(id),selected["command"].toString(),selected["behavior"].toString(),row["window"].toInt(),row["hold"].toInt()});
        }
        return result;
    }
    Profile profile;
    KeyboardDoubleTapProfiles &doubles;
    KeyboardHeldEditProfiles &holds;
    KeyboardHeldEditAdapter &adapter;
    GestureSpeedShortcut &speedKeys;
    DescriptorLoader loadDescriptors;
    std::function<bool()> applicationActive;
    KeyboardChordProfiles *chordProfiles;KeyboardChordInput chordInput;QJsonObject chordBindings;QHash<int,QStringList> chordIndex;bool replayingChord=false;double chordTime=0;
    QString preset;
    QJsonObject doubleBindings,doubleKeyTiming,holdBindings,nativeBindings,nativeActions;
    QSet<int> nativeActionKeys;
    QHash<QString,NativeCommandIdentity::Command> descriptors;
    QHash<int,std::uint32_t> heldKeys,tapKeys;
    NativeCommandDispatch dispatch;
    KeyboardDoubleTap tap;
    KeyboardHeldEditSession held;
    Retained press;
    QTimer timer;
    bool replaying=false,holdNativeAvailable=false;
    static double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
    bool eligible(QWidget *receiver=nullptr,bool activeGesture=false) const {
        if(!applicationActive() || QApplication::activeModalWidget())return false;
        auto *focus=QApplication::focusWidget();
        if(!focus && !activeGesture)return false;
        const auto blocked=[](QWidget *target) {
            if(textEditor(target))return true;
            for(auto *widget=target;widget;widget=widget->parentWidget())
                if(widget->inherits("UiActionsEditorDialogImp") || widget->objectName()=="openGateInputCustomizationPanel" ||
                   qobject_cast<QComboBox *>(widget))return true;
            return false;
        };
        if(blocked(focus) || (receiver!=focus && blocked(receiver)))return false;
        auto *main=resolveMainWindow();
        if(!main)return false;
        if(focus)return true;
        auto *window=QApplication::activeWindow();
        return window && !qobject_cast<QDialog *>(window) && (!receiver || receiver->window()==window);
    }
    bool doubleTapEligible(const QString &id) const {
        const auto command=descriptors.value(id);
        return NativeCommandDispatch::supports(command) && KeyboardGestureContext::allowsDoubleTap(command.nativeId,QApplication::focusWidget());
    }
    void cancelTap(){timer.stop();tap.cancel();press={};tapKeys.clear();}
    void cancel(){speedKeys.deactivate();markers.cancel();chordInput.cancel();cancelTap();heldKeys.clear();nativeActionKeys.clear();held.cancel();adapter.finish(false);}
    void execute(const QString &id) {
        auto command=descriptors.value(id);
        if(currentWorkspacePage(resolveMainWindow())=="edit")
            command=NativeCommandDescriptors::editTimelineTarget(command);
        if(!NativeCommandDispatch::supports(command))return;
        const auto result=dispatch.execute(command);
        const bool replayed=result.status==NativeCommandDispatch::Status::Disabled && command.nativeId=="clipToggleClipEnabled" && replayClipToggle();
        logEvent("keyboard.gesture.command",{{"command",id},{"native_id",command.nativeId},
            {"status",NativeCommandDispatch::statusName(result.status)},{"reason",result.reason},{"native_shortcut_replayed",replayed}});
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
            const auto id=doubleBindings[QKeySequence(int(decision.key)).toString(QKeySequence::PortableText)].toObject()["command"].toString();
            if(saved.target && QApplication::focusWidget()==saved.target && eligible() && doubleTapEligible(id))execute(id);
            return;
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
