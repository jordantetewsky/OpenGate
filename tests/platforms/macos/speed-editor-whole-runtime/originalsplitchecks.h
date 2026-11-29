// SPDX-License-Identifier: MIT
#pragma once
#include "continuouschecks.h"
#include "original-split-fixture.h"

namespace {
// Assembles the production original-SPLIT command and resolver with the same
// report/profile runtime used for every other whole-runtime check. Only native
// function effects, continuous operation calls and detector emissions substitute.
// Source-protocol availability is explicitly injected for these provisional
// adapter checks. Production resolve() keeps that unavailable gate closed.
struct WholeSplitFixture {
    QStringList events;
    ContinuousFixture operation;
    OriginalSplitFixture::Fixture native;
    Unbound::MacSpeedEditorOriginalSplit::Command split{native.api()};
    WholeFixture f;
    bool alternate=false;
    explicit WholeSplitFixture(bool sourceProtocol=false,Unbound::SpeedEditorOriginalDelivery::Port sourcePrepare={}):f(true,operationPort(),false,[this](const auto &command) {
        if(command.id!="speed-editor.original.split.press")return f.dispatch.execute(command);
        const auto effect=split.execute();WholeDispatch::Result result;
        result.status=effect.ok?WholeDispatch::Status::Invoked:WholeDispatch::Status::Unavailable;
        result.reason=effect.reason;return result;
    },{},[this,sourceProtocol](const auto &key,const auto &gesture,const Unbound::SpeedEditorNativeSource *) {
        auto outcome=Unbound::MacSpeedEditorOriginalSplit::resolve(key,gesture,[this]{return native.admission;},
            [](const QString &id){return ContinuousFixture::operations().contains(id);},[]{return true;});
        if(outcome.kind==Unbound::SpeedEditorOriginalCommands::Kind::Command)outcome.sourceProtocol=sourceProtocol;
        return outcome;
    },std::move(sourcePrepare)) {
        native.duringUp=[this]{events.append("native.single");};
        for(const auto &id:{QString("singleAction"),QString("doubleAction"),QString("holdAction")})
            QObject::connect(f.actions[id],&QAction::triggered,[this,id]{events.append(id);});
    }
    Unbound::SpeedEditorContinuousRuntime::Port operationPort() {
        auto port=operation.port();
        const auto begin=port.begin;const auto update=port.update;const auto finish=port.finish;
        port.begin=[this,begin](const QString &id){events.append("native.begin");return begin(id);};
        port.update=[this,update](qint32 units,double scale){events.append("native.update");return update(units,scale);};
        port.finish=[this,finish]{events.append("native.end");return finish();};return port;
    }
    bool saveOne(const QString &gesture,const QString &command="singleAction",const QString &scope={},const QString &modifier={}) {
        f.profiles->create("One SPLIT assignment");
        if(!modifier.isEmpty())f.profiles->setBehavior(modifier,"modifier");
        f.assign("split",gesture,command,modifier,scope);
        return f.profiles->save().isEmpty() && f.mappings.size()==(modifier.isEmpty()?1:2);
    }
    void down() {f.report(alternate?WholeFixture::buttons({47,15}):WholeFixture::buttons({47}));f.drain();}
    void up() {f.report(alternate?WholeFixture::buttons({15}):WholeFixture::buttons({}));f.drain();}
    void deliverGesture(const QString &gesture,bool drain=true) {
        if(const auto detector=f.detector())detector->deliver(gesture);
        if(drain)f.drain();
    }
    void tap() {down();up();deliverGesture("press");}
    void hold() {down();deliverGesture("hold");}
    void wheel(qint32 value) {f.report(WholeFixture::wheel(value));f.drain();}
};
}

template<class Check> void checkWholeOriginalSplit(Check check) {
    using namespace Unbound;
    for(const auto &gesture:SpeedEditorProfile::gestures("actions")) {
        WholeSplitFixture s;
        const auto verify=[&](bool pass,const char *behavior) {
            const auto message=("SPLIT / "+gesture+": "+behavior).toUtf8();check(pass,message.constData());
        };
        verify(s.saveOne(gesture),"one custom gesture is admitted from Native defaults");
        const auto saved=s.f.profiles->committedProfile();
        SpeedEditorProfiles reopened(s.f.directory.path()+"/profiles.json");
        verify(reopened.committedProfile()==saved,"exact one-row profile survives reopen");
        SpeedEditorRuntimeBindings bindings(saved);bool siblings=true;
        for(const auto &other:SpeedEditorProfile::gestures("actions"))if(other!=gesture)
            siblings=siblings && bindings.resolve("split",other,s.f.context.ids).kind==SpeedEditorRuntimeBindings::Kind::Native;
        verify(siblings,"four untouched siblings remain Native in committed resolver");
        s.tap();
        verify(gesture=="press"?(s.f.calls["singleAction"]==1 && !s.native.effects):
            (s.native.effects==1 && !s.f.calls["singleAction"]),"ordinary tap invokes either selected custom action or actual original adapter exactly once");
        verify(s.f.detectors.last()->doubles==(gesture=="double_press"),"Native no-double policy is retained unless custom double requires arbitration");
        if(gesture=="double_press") {
            const auto before=s.native.effects;s.down();s.up();s.down();s.up();s.deliverGesture("double_press");
            verify(s.f.calls["singleAction"]==1 && s.native.effects==before,"custom double has no original first-tap or second-tap effect");
        } else {
            const auto before=s.native.effects,custom=s.f.calls["singleAction"];s.tap();s.tap();
            verify(gesture=="press"?s.f.calls["singleAction"]==custom+2:s.native.effects==before+2,
                "two native-policy taps remain two separate singles");
        }
        const auto customBefore=s.f.calls["singleAction"];s.hold();
        verify(gesture=="hold"?(s.f.calls["singleAction"]==customBefore+1 && !s.operation.active):
            (s.operation.active && s.operation.begins==QStringList{"speed-editor.native.move"}),
            "hold respects its independent custom or native MOVE assignment");
        const auto beforeDirections=s.f.calls["singleAction"];
        s.wheel(-4096);s.wheel(4096);
        const bool customDirection=gesture=="hold_left" || gesture=="hold_right";
        const QList<qint32> expected=gesture=="hold_left"?QList<qint32>{4096}:
            gesture=="hold_right"?QList<qint32>{-4096}:QList<qint32>{-4096,4096};
        verify(s.operation.updates==expected && s.f.calls["singleAction"]==beforeDirections+(customDirection?5:0),
            "each held direction independently chooses native delta or assigned command");
        s.up();
        verify(!s.operation.active && s.operation.ends>=1 && s.f.nativePresses.isEmpty(),
            "release completes native transaction and raw original SPLIT never leaks");
        verify(s.f.profiles->committedProfile()==saved,"native execution never rewrites sibling rows");
    }
    for(const QString &scope:{QString("Edit"),QString("EditTimeline"),QString("modifier")})
        for(const auto &gesture:SpeedEditorProfile::gestures("actions")) {
            WholeSplitFixture s;const bool modifier=scope=="modifier";
            s.f.context={{"EditTimeline","Edit"},"timeline",{}};
            const auto verify=[&](bool pass,const char *behavior) {
                const auto message=("SPLIT / "+scope+" / "+gesture+": "+behavior).toUtf8();check(pass,message.constData());
            };
            verify(s.saveOne(gesture,"singleAction",modifier?QString():scope,modifier?QString("cut"):QString()),
                "single saved scoped row is admitted with Native siblings");
            s.alternate=modifier;s.down();
            verify(!s.f.detectors.isEmpty() && s.f.detectors.last()->doubles==(gesture=="double_press"),
                "effective scoped row selects this episode's native double policy");
            if(gesture=="press" || gesture=="double_press") {
                s.up();if(gesture=="double_press"){s.down();s.up();}s.deliverGesture(gesture);
            } else {
                s.deliverGesture("hold");
                if(gesture=="hold_left" || gesture=="hold_right")s.wheel(gesture=="hold_left"?-4096:4096);
                s.up();
            }
            const bool direction=gesture=="hold_left" || gesture=="hold_right";
            verify(s.f.calls["singleAction"]==(direction?5:1) && !s.native.effects && s.f.nativePresses.isEmpty(),
                "assigned gesture executes in saved page/panel/modifier scope without native tap fallthrough");
            s.alternate=false;s.f.report(WholeFixture::buttons({}));s.f.drain();
            if(!modifier)s.f.changeContext({{"ColorNodes","Color"},"color",{}});
            s.down();verify(!s.f.detectors.isEmpty() && !s.f.detectors.last()->doubles,
                "leaving assigned scope restores Native single-press timing policy");
            s.up();s.deliverGesture("press");s.tap();
            verify(s.native.effects==2 && s.f.calls["singleAction"]==(direction?5:1),
                "two ordinary taps outside scoped assignment each execute untouched Native single");
            const auto before=s.operation.begins.size();s.hold();s.wheel(4096);s.up();
            verify(s.operation.begins.size()==before+1 && !s.operation.active && s.operation.updates.last()==4096,
                "ordinary Native Hold and wheel resume outside alternate assignment");
        }
    {
        WholeSplitFixture s;check(s.saveOne("double_press","doubleAction",{},"cut"),"SPLIT alternate double saved");
        s.alternate=true;s.down();s.up();const auto alternate=s.f.detector();
        s.alternate=false;s.f.report(WholeFixture::buttons({}));s.f.drain();s.down();
        alternate->deliver("press");s.f.drain();
        check(s.native.effects==1 && !s.f.calls["doubleAction"] && !s.f.detector()->doubles,
            "second press after modifier release uses ordinary Native policy and preserves earlier alternate-layer single");
        s.up();s.deliverGesture("press");s.tap();
        check(s.native.effects==3,"pending alternate single and fresh ordinary taps each retain original Native tap");
        s.alternate=true;s.down();s.up();s.down();s.up();s.deliverGesture("double_press",false);
        s.alternate=false;s.f.report(WholeFixture::buttons({}));s.f.drain();
        check(s.f.calls["doubleAction"]==1 && s.native.effects==3,
            "double recognized while modifier held retains its chord assignment across delayed GUI delivery");
    }
    {
        WholeSplitFixture s;check(s.saveOne("double_press","doubleAction"),"SPLIT early-wheel test admits Native siblings");
        s.down();s.wheel(4096);s.up();s.deliverGesture("press");
        check(s.native.effects==1 && s.operation.begins.isEmpty() && s.operation.updates.isEmpty() && !s.f.calls["doubleAction"],
            "Native wheel before hold recognition is ignored without suppressing the untouched original tap");
    }
    for(bool changesContext:{false,true}) {
        WholeSplitFixture s;check(s.saveOne("hold","holdAction"),"SPLIT custom Hold preserves Native wheel assignments");
        if(changesContext)QObject::connect(s.f.actions["holdAction"],&QAction::triggered,[&s]{s.f.context={{"ColorNodes"},"new-context",{}};});
        s.down();s.deliverGesture("hold",false);s.f.report(WholeFixture::wheel(4096));s.f.drain();
        check(changesContext?(s.events==QStringList{"holdAction"} && !s.operation.active):
            s.events==QStringList{"holdAction","native.begin","native.update"},
            changesContext?"custom Hold context change cancels following queued Native movement":
                "custom Hold executes before following Native wheel begin/update in the same drain");
        s.up();
    }
    {
        WholeSplitFixture s;check(s.saveOne("hold_left"),"SPLIT mixed direction handoff admitted");
        s.hold();s.wheel(4096);s.events.clear();s.wheel(-4096);
        check(s.events.size()==6 && s.events.first()=="native.end" && s.f.calls["singleAction"]==5 && !s.operation.active,
            "custom direction completes the original native transaction before dispatching its command steps");
        s.events.clear();s.wheel(4096);
        check(s.events==QStringList{"native.begin","native.update"} && s.operation.begins.size()==2,
            "return to untouched Native direction begins a fresh owned transaction");
        s.operation.incompleteEnd=true;s.wheel(-4096);
        check(s.f.calls["singleAction"]==5 && s.operation.active,"incomplete native cleanup prevents custom direction execution");
        s.operation.incompleteEnd=false;s.f.drain();
        check(!s.operation.active && s.f.calls["singleAction"]==5,"cleanup completes without replaying dropped custom steps");
        s.wheel(-4096);check(s.f.calls["singleAction"]==10,"fresh custom motion executes after native cleanup finishes");s.up();
    }
    {
        WholeSplitFixture s;check(s.saveOne("double_press","doubleAction"),"SPLIT cancellation profile saved");
        s.hold();s.f.block="modal-dialog";s.f.drain();
        check(!s.operation.active && s.operation.ends==1,"modal transition ends untouched Native MOVE without another raw report");
        s.f.block.clear();s.up();s.hold();s.f.context={{"EditInspector"},"inspector-owner",{}};s.f.drain();
        check(!s.operation.active && s.operation.ends==2,"focus transition ends original Native transaction");
        s.up();s.hold();s.f.filter.retire(1);s.f.drain();
        check(!s.operation.active && s.operation.ends==3,"disconnect retires original Native transaction");
        s.f.filter.connect(2); // Reconnect requires its own generation; stale 1 cannot act.
        const auto before=s.native.effects;s.deliverGesture("press");
        check(s.native.effects==before,"retired detector emission cannot invoke original tap after disconnect");
    }
    {
        WholeSplitFixture s;check(s.saveOne("press"),"SPLIT editing transitions start with one custom application gesture");
        const auto change=[&](QJsonObject value) {
            return s.f.profiles->assign("split","press",std::move(value),{},"EditTimeline").isEmpty() &&
                s.f.profiles->save().isEmpty();
        };
        check(change({{"disabled",true}}),"panel Disabled saves over custom application press");s.tap();
        check(!s.native.effects && !s.f.calls["singleAction"],"Disabled replaces both inherited custom and original tap");
        s.hold();s.wheel(4096);s.up();check(s.operation.ends==1,"Disabled press leaves original Hold and wheel transaction intact");
        check(change({}),"removal restores context inheritance without reopening");s.tap();
        check(s.f.calls["singleAction"]==1 && !s.native.effects,"removed panel override inherits application custom single");
        check(change({{"native",true}}),"explicit panel Native saves independently of application command");s.tap();
        check(s.native.effects==1 && s.f.calls["singleAction"]==1,"explicit Native invokes original tap instead of inherited custom");
        check(change({{"unassigned",true}}),"explicit unassigned panel press saves");s.tap();
        check(s.native.effects==1 && s.f.calls["singleAction"]==1,"unassigned press does not silently execute original or inherited command");
        check(change({{"command","doubleAction"}}),"same panel gesture can be reassigned immediately");s.tap();
        check(s.f.calls["doubleAction"]==1 && s.native.effects==1,"reassignment dispatches exact new command without original action");
        s.f.changeContext({{"ColorNodes"},"color",{}});s.tap();
        check(s.f.calls["singleAction"]==2 && s.f.calls["doubleAction"]==1,"leaving panel restores saved application command");
    }
    {
        WholeSplitFixture s;check(s.saveOne("double_press","doubleAction"),"SPLIT profile cancellation saved");
        const auto profile=s.f.profiles->activeId();s.down();s.up();auto stale=s.f.detectors.last();
        s.f.profiles->select(SpeedEditorProfile::nativeId());stale->deliver("press");s.f.drain();
        check(!s.native.effects && !s.f.calls["doubleAction"],"profile switch cancels pending original single and custom double");
        s.f.profiles->select(profile);s.hold();s.f.profiles->select(SpeedEditorProfile::nativeId());
        check(!s.operation.active && s.operation.ends==1,"profile switch completes owned original MOVE transaction");
        s.up();s.f.profiles->select(profile);
        s.f.profiles->assign("split","double_press",{{"unassigned",true}});s.f.profiles->save();s.tap();
        check(s.native.effects==1 && !s.f.calls["doubleAction"],"removing custom double preserves untouched original single immediately");
        s.f.assign("split","double_press","singleAction");s.f.profiles->save();s.down();s.up();s.down();s.up();s.deliverGesture("double_press");
        check(s.f.calls["singleAction"]==1 && s.native.effects==1,"reassignment works without reopening or native single leakage");
    }
}
