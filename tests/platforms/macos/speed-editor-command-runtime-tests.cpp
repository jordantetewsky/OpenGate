// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorcommandruntime.h"
#include "../../../src/core/trackpadgesturemonitor.h"
#include <QTemporaryDir>
#include <cstdio>

namespace {
using Runtime=Unbound::SpeedEditorCommandRuntime;
using Dispatch=Unbound::NativeCommandDispatch;
struct Fixture {
    QTemporaryDir directory;
    std::shared_ptr<Unbound::SpeedEditorProfiles> profiles=std::make_shared<Unbound::SpeedEditorProfiles>(directory.path()+"/profiles.json");
    QMenu menu;
    QAction *marker=menu.addAction("Translated marker"),*other=menu.addAction("Other translated command");
    QAction *split=menu.addAction("Split");
    QList<Runtime::Mapping> mappings;
    QList<Runtime::Request> ready;
    int consumed=0,nativeCalls=0,markerCalls=0,otherCalls=0,acquired=0,released=0,captured=0,executed=0;
    quint64 epoch=1;
    QString acquireError,block,inputFailure;
    QStringList contexts{"EditTimeline"};
    int wheels=0,commits=0,cancels=0;
    QList<int> turns;
    bool workspace=true;
    Dispatch dispatch;
    std::unique_ptr<Runtime> runtime;
    Fixture():dispatch([]{return true;},[this]{return QList<Dispatch::Candidate>{{marker,&menu},{other,&menu},{split,&menu}};},
        [this](QAction *,QMenu *owner){return owner==&menu;}) {
        marker->setObjectName("markAddMarker");other->setObjectName("someOtherAction");
        QObject::connect(marker,&QAction::triggered,[this]{++markerCalls;});
        QObject::connect(other,&QAction::triggered,[this]{++otherCalls;});
        Runtime::Port port;
        port.controls={{"cam_7",7,31},{"roll",19,43},{"cut",15,314},{"dis",16,315},{"smth_cut",17,316},{"jog",29,0,false},{"audio_only",38,356,false}};
        port.controls.append({"smart_insrt",1,308});
        port.controls.append({"src_owr",6,313});
        port.acquire=[this]{++acquired;return acquireError;};
        port.publish=[this](const QList<Runtime::Mapping> &next){mappings=next;++epoch;};
        port.takeReady=[this]{const auto next=ready;ready.clear();return next;};
        port.release=[this]{++released;return true;};
        port.nativeTap=[this](const QString &key){nativeTaps.append(key);return QString{};};
        port.inputFailure=[this]{return inputFailure;};
        port.capture=[this](const QSet<QString> &ids){
            ++captured;Unbound::NativeCommandDescriptors::Snapshot out;
            out.status=Unbound::NativeCommandDescriptors::Status::Ready;
            for(const auto &id:ids) {
                if(id=="savedMarkerAlias")out.commands.insert(id,{id,"markAddMarker",{}});
                else if(id=="someOtherAction" || id.startsWith("editSelectClipsSelectAll") || id=="editM2SplitClip")
                    out.commands.insert(id,{id,id,{}});
                else out.missing.insert(id);
            }
            return out;
        };
        port.inspect=[this](const auto &command){return dispatch.inspect(command);};
        port.execute=[this](const auto &command){++executed;return dispatch.execute(command);};
        port.blocked=[this]{return block;};port.workspaceReady=[this]{return workspace;};
        port.contexts=[this]{return contexts;};
        port.openColor=[this](const QString &) -> Runtime::ColorWheel {
            ++wheels;
            return {[this](int steps){turns.append(steps);return true;},
                    [this](bool commit){if(commit)++commits;else ++cancels;return true;}};
        };
        port.motion=[this](const QString &id,int steps,bool finish) {
            if(finish)motion.clear();
            else motion.append(id+QString::number(steps));
            return QString{};
        };
        runtime=std::make_unique<Runtime>(profiles,std::move(port));runtime->refresh();
    }
    QString configure(const QString &key,const QString &command="savedMarkerAlias") {
        auto error=profiles->assign(key,"press",{{"command",command}});if(!error.isEmpty())return error;
        for(const auto &gesture:Unbound::SpeedEditorProfile::gestures("actions"))if(gesture!="press") {
            error=profiles->assign(key,gesture,{{"disabled",true}});if(!error.isEmpty())return error;
        }
        return {};
    }
    QStringList motion,nativeTaps;
    void press(int logicalKey,int value=1,double time=0,int steps=0) {
        for(const auto &mapping:mappings)if(mapping.logicalKey==logicalKey) {
            ++consumed;ready.append({mapping.token,logicalKey,1,epoch,value,time,steps});return;
        }
        if(value==1)++nativeCalls;
    }
};
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);int failures=0;
    const auto check=[&](bool pass,const char *message){if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    using namespace Unbound;
    const auto dialAngle=[](QWidget &monitor) {
        QElapsedTimer timer;
        timer.start();
        while(timer.elapsed()<35)QApplication::processEvents();
        const auto *diagram=dynamic_cast<SpeedEditorDiagram *>(monitor.findChild<QWidget *>("openGateSpeedEditorDiagram"));
        return diagram?diagram->button("dial")->dialAngle():0.;
    };
    {
        Fixture f;
        using Op=SpeedEditorPrecision::Operation;
        using Mode=GestureSpeed::Mode;
        auto &precision=f.runtime->wheelPrecision();
        check(f.profiles->create("Rates").isEmpty() &&
              f.profiles->assign("cut","press",{{"command","cycle-gesture-speed"}}).isEmpty() &&
              f.profiles->assign("roll","hold",{{"command","speed-editor.native.roll"}}).isEmpty() &&
              f.profiles->save().isEmpty(),"save wheel speed and Roll");
        const auto id=f.profiles->activeId();
        TrackpadGestureMonitor monitor(nullptr);
        monitor.setAttribute(Qt::WA_DontShowOnScreen);
        monitor.resize(920,430);
        monitor.show();
        monitor.findChild<QComboBox *>("openGateMonitorDevice")->setCurrentIndex(2);
        app.processEvents();
        auto *toggle=monitor.findChild<QToolButton *>("openGateWheelPrecisionToggle");
        toggle->click();
        auto *pane=monitor.findChild<QWidget *>("openGateWheelPrecisionPane");
        check(pane->isVisible() && precision.isExpanded(),"open the third pane");
        for(int i=0;i<SpeedEditorPrecision::count;++i) {
            const auto name=SpeedEditorPrecision::id(Op(i));
            const auto mode=Mode(i%3);
            auto *key=monitor.findChild<QAbstractButton *>("openGateWheel"+name+GestureSpeed::label(mode));
            key->click();
            check(precision.mode(Op(i))==mode,"independent precision button");
        }
        for(auto size:{QSize(370,250),QSize(720,420),QSize(1400,650)}) {
            monitor.resize(size);
            app.processEvents();
            const auto bounds=[&](QWidget *w){return QRect(w->mapTo(&monitor,{}),w->size());};
            auto *action=monitor.findChild<QWidget *>("openGateSpeedEditorAction");
            auto *device=monitor.findChild<QWidget *>("openGateSpeedEditorDiagram");
            check(!bounds(action).intersects(bounds(pane)) && !bounds(device).intersects(bounds(action)) &&
                  !bounds(toggle).intersects(bounds(pane)) && monitor.rect().contains(bounds(toggle)),"monitor panes and speed controls fit");
        }
        f.press(19);f.runtime->drain();
        check(precision.current()==Op::Roll && monitor.findChild<QLabel *>("openGateWheelLabelActive")->text()=="Roll",
              "held edit selects its row before turning");
        f.press(15);f.press(15,0);f.runtime->drain();
        check(precision.mode(Op::Roll)==Mode::Normal && precision.mode(Op::Jog)==Mode::Fine,
              "mapped command changes only the held rate");
        f.press(19,0);f.runtime->drain();
        check(precision.current()==Op::Jog,"release returns to Jog");
        f.press(15);f.press(15,0);f.runtime->drain();
        check(precision.mode(Op::Jog)==Mode::Normal,"idle speed command changes Jog");
        SpeedEditorPrecision reopened(f.profiles->precisionPath());
        reopened.selectProfile(id);
        check(reopened.isExpanded(),"pane persists");
        for(int i=0;i<SpeedEditorPrecision::count;++i)
            check(reopened.mode(Op(i))==precision.mode(Op(i)),"rate persists across restart");
        check(f.profiles->create("Second").isEmpty() && !precision.isExpanded(),"new profile has its own pane");
        check(f.profiles->select(id).isEmpty() && precision.isExpanded(),"return to previous profile");
        monitor.hide();
    }
    {
        Fixture f;
        check(f.profiles->create("Chords").isEmpty() &&
              f.profiles->assignChord("cut+dis","savedMarkerAlias").isEmpty() &&
              f.profiles->assignChord("cut+dis+smth_cut","someOtherAction").isEmpty() &&
              f.profiles->save().isEmpty(),"save overlapping chords");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(16,1,time);f.press(15,1,time+.02);f.press(17,1,time+.04);
        f.press(16,0,time+.05);f.press(15,0,time+.06);f.press(17,0,time+.07);
        f.runtime->drain();
        check(f.otherCalls==1 && !f.markerCalls && f.nativeTaps.isEmpty(),"longer chord wins without leaking individual presses");
        f.press(15,1,time+.2);f.press(16,1,time+.23);f.press(15,0,time+.25);f.press(16,0,time+.27);
        f.runtime->drain();
        check(f.otherCalls==1 && f.markerCalls==1 && f.nativeTaps.isEmpty(),"shorter chord fires once on release");
    }
    {
        Fixture f;
        const QString marker="OpenGate - Add-Edit Marker Color";
        check(f.profiles->create("Marker hold").isEmpty() &&
              f.profiles->assign("audio_only","press",{{"unassigned",true}}).isEmpty() &&
              f.profiles->assign("audio_only","hold",{{"command",marker}}).isEmpty() &&
              f.profiles->assign("roll","press",{{"unassigned",true}}).isEmpty() &&
              f.profiles->save().isEmpty(),"save a held marker wheel and an unrelated key");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(38,1,time);f.press(38,0,time+.1);f.runtime->drain();
        check(!f.wheels && !f.commits,"a short press does not place a marker");
        TrackpadGestureMonitor monitor(nullptr);
        monitor.setAttribute(Qt::WA_DontShowOnScreen);
        monitor.resize(440,310);
        monitor.show();
        QApplication::processEvents();
        f.press(38,1,time+.2);f.press(38,2,time+.3,2);f.runtime->drain();
        const auto clockwise=dialAngle(monitor);
        f.press(38,2,time+.4,-3);f.runtime->drain();
        check(qAbs(clockwise-2*qDegreesToRadians(5.))<.0001 &&
              qAbs(dialAngle(monitor)+qDegreesToRadians(5.))<.0001 && f.turns==QList<int>{2,-3},
              "Marker Color follows both wheel directions and preserves selector steps");
        f.press(19,1,time+.5);f.press(19,0,time+.6);f.runtime->drain();
        check(f.wheels==1 && !f.commits,"hold opens once and another key cannot confirm it");
        f.press(38,0,time+.7);f.press(38,0,time+.8);f.runtime->drain();
        check(f.commits==1 && !f.executed,"the opening button confirms once without invoking the workflow twice");
        f.press(38,1,time+1);f.press(19,1,time+1.4);f.runtime->drain();
        f.block="dialog-active";f.press(38,0,time+1.5);f.runtime->drain();
        check(f.wheels==2 && f.commits==1 && f.cancels==1,"a blocked release cancels the owned wheel");
    }
    {
        Fixture f;
        SpeedEditorMonitorFeed::Frame last;
        SpeedEditorMonitorFeed::subscribe([&](const auto &frame){last=frame;});
        f.ready.append({0,29,1,f.epoch,2,1,0,1});
        f.runtime->drain();
        check(last.mode=="jog" && f.acquired==1 && f.mappings.isEmpty(),"Native profile observes a mode without remapping it");
        f.ready.append({0,15,1,f.epoch,1,2,0,1});
        f.runtime->drain();
        check(last.held.contains("cut"),"native press lights the key");
        SpeedEditorMonitorFeed::subscribe({});
        f.ready.append({0,15,1,f.epoch,0,3,0,1});
        f.runtime->drain();
        check(!f.ready.isEmpty(),"hidden native monitor stops polling");
    }
    {
        Fixture f;
        check(f.profiles->create("Continuous trim").isEmpty() && f.configure("cut","speed-editor.native.append").isEmpty() &&
              f.profiles->assign("cut","hold",{{"command","speed-editor.native.roll"}}).isEmpty() &&
              f.profiles->assign("cut","hold_left",{{"unassigned",true}}).isEmpty() &&
              f.profiles->assign("cut","hold_right",{{"unassigned",true}}).isEmpty() &&
              f.profiles->save().isEmpty(),"native edit and native tap can share one button");
        f.press(15,1,1);f.press(15,2,1.4,2);f.runtime->drain();
        check(f.motion==QStringList{"speed-editor.native.roll2"} && f.nativeTaps.isEmpty(),
              "a held native edit consumes a signed turn");
        f.press(15,0,1.5);f.press(15,1,2);f.press(15,0,2.1);f.runtime->drain();
        check(f.motion.isEmpty() && f.nativeTaps==QStringList{"appnd"} && !f.executed,
              "release finishes the edit and only a separate tap invokes Append");
    }
    {
        Fixture f;
        check(f.profiles->create("Cut color").isEmpty() && f.configure("cut","someOtherAction").isEmpty() &&
              f.profiles->assign("cut","hold",{{"command","OpenGate - Clip Color Selector"}}).isEmpty() &&
              f.profiles->assign("cut","hold_left",{{"unassigned",true}}).isEmpty() &&
              f.profiles->assign("cut","hold_right",{{"unassigned",true}}).isEmpty() &&
              f.profiles->save().isEmpty(),"save Cut color without direction assignments");
        check(f.mappings.size()==1 && f.mappings.first().left && f.mappings.first().right,"hold owns both directions");
        TrackpadGestureMonitor monitor(nullptr);
        monitor.setAttribute(Qt::WA_DontShowOnScreen);
        monitor.resize(440,310);
        check(!SpeedEditorMonitorFeed::observed() && !monitor.findChild<QWidget *>("openGateSpeedEditorDiagram"),"hidden monitor owns no device view");
        monitor.show();
        QApplication::processEvents();
        check(!monitor.findChild<QWidget *>("openGateSpeedEditorDiagram"),"Auto waits for a device event before creating the Speed Editor view");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(15,1,time);f.press(15,2,time+.02,3);
        f.runtime->drain();
        const auto clockwise=dialAngle(monitor);
        f.contexts=QStringList{"Viewer"};
        f.press(15,2,time+.4,-2);f.press(15,0,time+.5);
        f.runtime->drain();
        check(f.wheels==1 && f.turns==QList<int>{3,-2} && f.commits==1 && !f.executed,
              "early turn opens color and reversal previews before a single release commit");
        auto *diagram=dynamic_cast<SpeedEditorDiagram *>(monitor.findChild<QWidget *>("openGateSpeedEditorDiagram"));
        check(diagram && diagram->isVisible() && diagram->button("cut")->toolTip().contains("Clip Color Selector"),
              "Auto shows the committed Cut mappings");
        const auto reversed=dialAngle(monitor);
        check(diagram && clockwise>0 && reversed>0 && reversed<clockwise && !diagram->button("cut")->isDown(),
              "Clip Color follows both directions and release clears the pressed state");
        auto *last=monitor.findChild<QLabel *>("openGateSpeedEditorLastCommand");
        check(last && last->text().contains("Clip Color"),"the command has a dedicated label after release");
        monitor.hide();
        check(last && last->toolTip()=="Clip Color Selector","hiding the monitor retains the last command");
        check(!SpeedEditorMonitorFeed::observed() && !TrackpadMonitorFeed::observed(),"hiding disconnects both feeds");
        monitor.show();
        QApplication::processEvents();
        TrackpadMonitorFeed::publish({.5,.5,1,0,"edit",{}});
        TrackpadMonitorFeed::publish({.5,.5,3,0,"edit",{}});
        TrackpadMonitorFeed::Frame coast{.5,.5,0,2,"edit","Timeline Jog"};
        coast.coasting=true;
        TrackpadMonitorFeed::publish(coast);
        check(diagram->isVisible() && last->toolTip()=="Clip Color Selector",
              "Auto remembers the device and command through reopen, contact and stale momentum");
        TrackpadMonitorFeed::publish({.5,.5,3,1,"edit","Timeline Jog"});
        check(!diagram->isVisible(),"a new trackpad gesture takes over Auto");
        monitor.hide();
        f.press(15,1,time+.6);f.press(15,0,time+.65);f.runtime->drain();
        check(f.otherCalls==1 && f.wheels==1,"a short press preserves the ordinary command");
    }
    {
        Fixture f;
        check(f.profiles->create("Drag axis").isEmpty() &&
              f.profiles->assign("dis","press",{{"unassigned",true}}).isEmpty() &&
              f.profiles->assign("dis","double_press",{{"unassigned",true}}).isEmpty() &&
              f.profiles->setBehavior("smth_cut","modifier").isEmpty() &&
              f.profiles->assign("dis","hold_left",{{"command","horizontal-drag-left"}}).isEmpty() &&
              f.profiles->assign("dis","hold_right",{{"command","horizontal-drag-right"}}).isEmpty() &&
              f.profiles->assign("cut","press",{{"command","cycle-gesture-speed"}}).isEmpty() &&
              f.profiles->assign("dis","hold_left",{{"command","vertical-drag-down"}},"smth_cut").isEmpty() &&
              f.profiles->assign("dis","hold_right",{{"command","vertical-drag-up"}},"smth_cut").isEmpty() &&
              f.profiles->save().isEmpty(),"save DIS and Smooth Cut axis chord");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        TrackpadGestureMonitor monitor(nullptr);
        monitor.setAttribute(Qt::WA_DontShowOnScreen);
        monitor.resize(640,360);
        monitor.show();
        f.press(16,1,time);f.press(16,2,time+.1,1);f.press(16,2,time+.11,1);f.runtime->drain();
        QElapsedTimer redraw;
        redraw.start();
        while(redraw.elapsed()<35)QApplication::processEvents();
        auto *diagram=dynamic_cast<SpeedEditorDiagram *>(monitor.findChild<QWidget *>("openGateSpeedEditorDiagram"));
        const auto *last=monitor.findChild<QLabel *>("openGateSpeedEditorLastCommand");
        check(diagram && diagram->button("dial")->dialAngle()>0 && last && last->toolTip()=="Drag Selected Clips",
              "clockwise DIS displays the clip drag with forward wheel rotation");
        auto *dis=diagram->button("dis");
        check(dis->assignmentLabel()=="Move" && dis->secondaryAssignmentLabel()=="Hold + dial" &&
              dis->toolTip().contains("While SMTH CUT is held") && dis->toolTip().contains("Move Up"),
              "direction-only assignments show movement and both layers");
        QHelpEvent hover(QEvent::ToolTip,dis->geometry().center(),dis->mapToGlobal(dis->rect().center()));
        QApplication::sendEvent(diagram,&hover);
        check(QToolTip::text()==dis->toolTip() && diagram->selectedKey().isEmpty(),"monitor hover shows mappings without selecting a key");
        QToolTip::hideText();
        f.contexts=QStringList{"Viewer"};
        f.press(15,1,time+.15);f.press(15,0,time+.16);
        f.press(17,1,time+.2);
        f.press(16,2,time+.3,1);f.press(16,2,time+.4,-1);f.press(17,0,time+.5);
        f.press(16,2,time+.6,-1);f.press(16,2,time+.61,-1);f.press(16,2,time+.62,1);
        f.runtime->drain();
        check(f.motion==QStringList{"horizontal-drag-right2","vertical-drag-up1","vertical-drag-down-1",
                                     "horizontal-drag-left-3","horizontal-drag-right1"},
              "same-direction turns share an update without merging direction changes or modifier edges");
        using Speed=Unbound::GestureSpeed;
        check(f.runtime->wheelPrecision().current()==SpeedEditorPrecision::Operation::Drag &&
              f.runtime->wheelPrecision().mode(SpeedEditorPrecision::Operation::Drag)==Speed::Mode::Fast &&
              Speed::session().mode(Speed::Action::Drag)==Speed::Mode::Normal,"speed key cycles only the wheel drag");
        Speed::session().select(Speed::Action::Drag,Speed::Mode::Normal);
        f.press(16,0,time+.7);f.runtime->drain();
        check(f.motion.isEmpty() && !f.executed,"only the drag owner's release finishes");
        f.press(17,1,time+.8);f.press(16,1,time+.9);f.press(16,2,time+1.,1);f.runtime->drain();
        check(f.motion==QStringList{"vertical-drag-up1"},"modifier first also moves vertically");
        f.press(16,0,time+1.1);f.press(17,0,time+1.2);f.runtime->drain();
    }
    {
        Fixture f;
        check(f.profiles->create("Double layers").isEmpty() && f.configure("cam_7").isEmpty() &&
              f.profiles->setBehavior("smth_cut","modifier").isEmpty() &&
              f.profiles->assign("cam_7","double_press",{{"command","someOtherAction"}}).isEmpty() &&
              f.profiles->assign("cam_7","double_press",{{"command","savedMarkerAlias"}},"smth_cut").isEmpty() &&
              f.profiles->save().isEmpty(),"save different double actions on the same single");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(17,1,time-1);
        f.press(7,1,time-.99);f.press(7,0,time-.97);
        f.press(17,0,time-.96);
        f.press(7,1,time-.92);f.press(7,0,time-.9);
        f.runtime->drain();
        check(f.markerCalls==2 && !f.otherCalls,"taps across a modifier boundary remain two singles");
    }
    {
        Fixture f;
        int splits=0;
        QObject::connect(f.split,&QAction::triggered,[&]{++splits;});
        f.split->setObjectName("timelineSplitClip");
        f.marker->setObjectName("timelineSelectClipsForwardSelectAllAfter");
        f.other->setObjectName("timelineSelectClipsBackwardSelectAllBefore");
        QStringList observed;
        auto *activity=NativeCommandActivity::shared();
        const auto subscription=activity->subscribeActions(&f.menu,[&](QAction *action){observed.append(action->objectName());});
        check(f.profiles->create("Timeline actions").isEmpty() &&
              f.configure("smart_insrt","editSelectClipsSelectAllAfter").isEmpty() &&
              f.profiles->assign("smart_insrt","double_press",{{"command","editSelectClipsSelectAllBefore"}}).isEmpty() &&
              f.configure("src_owr","editM2SplitClip").isEmpty() && f.profiles->save().isEmpty() &&
              f.mappings.size()==2,"saved timeline aliases resolve against native Edit actions");
        const auto now=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(1,1,now-.5);f.press(1,0,now-.46);f.runtime->drain();
        check(f.markerCalls==1 && !f.otherCalls && !f.nativeCalls,"single SMART INSRT invokes Forward on All Tracks once");
        f.press(1,1,now);f.press(1,0,now+.02);f.press(1,1,now+.07);f.press(1,0,now+.09);f.runtime->drain();
        check(f.markerCalls==1 && f.otherCalls==1 && !f.nativeCalls,"double SMART INSRT invokes only Backward on All Tracks");
        f.press(6,1,now+.2);f.press(6,0,now+.23);f.runtime->drain();
        check(splits==1 && !f.nativeCalls,"SOURCE OVERWRITE invokes the Edit split action");
        check(observed==QStringList{"timelineSelectClipsForwardSelectAllAfter","timelineSelectClipsBackwardSelectAllBefore","timelineSplitClip"},
              "each physical command reaches the existing native action observer exactly once");
        activity->unsubscribe(subscription);
    }
    {
        Fixture f;
        check(f.profiles->create("Saved command flow").isEmpty() && f.configure("cam_7").isEmpty(),"prepare arbitrary physical key through real profile owner");
        const auto custom=f.profiles->activeId();
        check(f.mappings.isEmpty() && f.captured==0,"draft mapping never captures native catalog or publishes hardware ownership");
        f.press(7);f.runtime->drain();
        check(f.nativeCalls==1 && f.markerCalls==0,"unsaved draft leaves physical input native");
        check(f.profiles->save().isEmpty() && f.mappings.size()==1 && f.acquired==1,"Save activates admitted button mapping");
        f.press(7);f.runtime->drain();
        check(f.markerCalls==1 && f.otherCalls==0 && f.consumed==1 && f.executed==1 && f.nativeCalls==1,
            "physical request dispatches exact saved alias through native QAction once without native fallback");
        const auto original=f.mappings.first();
        check(f.profiles->assign("cam_7","press",{{"unassigned",true}}).isEmpty(),"clear assignment as draft");
        f.press(7,0);f.press(7);f.runtime->drain();
        check(f.markerCalls==2,"draft clear keeps committed command active");
        check(f.profiles->save().isEmpty() && f.mappings.size()==1,"saved clear consumes the physical button without running the old action");
        f.press(7);f.press(7,0);f.runtime->drain();
        check(f.markerCalls==2 && f.nativeCalls==1,"cleared gesture does not fall back to native");
        check(f.configure("cam_7","someOtherAction").isEmpty() && f.profiles->save().isEmpty(),"reassign immediately without reopening editor");
        // Old request has the current physical epoch but an obsolete profile token.
        f.ready.append({original.token,original.logicalKey,1,f.epoch});f.runtime->drain();
        check(f.markerCalls==2 && f.otherCalls==0,"current-epoch request with stale profile token is ignored");
        f.press(7);f.runtime->drain();check(f.otherCalls==1,"replacement command executes on same physical button");
        f.other->setEnabled(false);const auto nativeBefore=f.nativeCalls,consumedBefore=f.consumed;
        f.press(7);f.runtime->drain();
        check(f.otherCalls==1 && f.nativeCalls==nativeBefore && f.consumed==consumedBefore+1,"disabled native QAction consumes custom input without falling back");
        f.runtime->refresh();check(f.mappings.size()==1,"disabled native action remains an admitted saved mapping");
        f.other->setEnabled(true);
        check(f.profiles->select(SpeedEditorProfile::nativeId()).isEmpty() && f.mappings.isEmpty(),"select Native profile immediately stops remapping");
        f.press(7);f.runtime->drain();check(f.nativeCalls==nativeBefore+1 && f.otherCalls==1,"Native profile delivers original physical action");
        check(f.profiles->select(custom).isEmpty() && f.mappings.size()==1,"select custom profile restores saved mapping");
        check(f.profiles->assign("cam_7","double_press",{{"command","savedMarkerAlias"}}).isEmpty() && f.profiles->save().isEmpty(),"persist custom double gesture");
        check(f.mappings.size()==1,"a double press keeps the button mapped");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(7,1,time);f.press(7,0,time+.01);f.press(7,1,time+.05);f.press(7,0,time+.06);
        const auto before=f.markerCalls;
        f.runtime->drain();
        check(f.markerCalls==before+1 && f.otherCalls==1,"double executes once without the single");
        f.press(7,1,time-1);f.press(7,0,time-.99);f.runtime->drain();
        check(f.otherCalls==2,"a single still runs after the double window");
    }
    {
        Fixture f;
        check(f.profiles->create("Modifier and hold").isEmpty() && f.configure("cam_7").isEmpty(),"create a saved chord profile");
        check(f.profiles->setBehavior("roll","modifier").isEmpty(),"configure modifier");
        check(f.profiles->assign("cam_7","press",{{"command","someOtherAction"}},"roll").isEmpty(),"assign a chord");
        check(f.profiles->assign("cam_7","hold",{{"command","someOtherAction"}}).isEmpty() && f.profiles->save().isEmpty(),"save hold and chord");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(19,1,time);f.press(7,1,time+.01);f.press(7,0,time+.02);f.press(19,0,time+.03);
        f.runtime->drain();
        check(f.otherCalls==1 && f.markerCalls==0,"held button changes the second button's assignment");
        f.press(7,1,time+.1);f.press(7,0,time+.45);f.runtime->drain();
        check(f.otherCalls==2 && f.markerCalls==0,"hold fires once and suppresses the single");
        check(f.profiles->assign("dial","left",{{"command","vertical-drag-down"}},"roll").isEmpty() &&
              f.profiles->assign("dial","right",{{"command","vertical-drag-up"}},"roll").isEmpty() &&
              f.profiles->save().isEmpty(),"save modifier plus jog assignment");
        f.press(19,1,time+.5);f.press(19,2,time+.51,2);f.press(19,2,time+.52,-1);f.runtime->drain();
        check(f.motion==QStringList{"vertical-drag-up2","vertical-drag-down-1"},"jog follows saved modifier directions while held");
        f.press(19,0,time+.53);f.runtime->drain();check(f.motion.isEmpty(),"release finishes mapped motion");
    }
    {
        Fixture f;
        check(f.profiles->create("Dial zoom").isEmpty() &&
              f.profiles->assign("cam_7","press",{{"command","someOtherAction"}}).isEmpty() &&
              f.profiles->assign("cam_7","hold",{{"command","timeline-zoom"}}).isEmpty() &&
              f.profiles->save().isEmpty(),"save a single bidirectional Zoom assignment");
        check(f.mappings.size()==1 && f.mappings.first().left && f.mappings.first().right,"hold captures the dial");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(7,1,time);f.press(7,2,time+.3,3);f.press(7,2,time+.4,-2);f.runtime->drain();
        check(f.motion==QStringList{"timeline-zoom3","timeline-zoom-2"} && f.executed==0,
              "hold delivers signed motion without a separate hold or press action");
        f.press(7,0,time+.5);f.runtime->drain();
        check(f.motion.isEmpty() && f.executed==0,"release stops the zoom");
        f.press(7,1,time+.6);f.press(7,0,time+.65);f.runtime->drain();
        check(f.otherCalls==1 && f.motion.isEmpty(),"a tap still runs the single press after a zoom");
        f.executed=0;
        check(f.profiles->assign("cam_7","press",{{"unassigned",true}}).isEmpty() &&
              f.profiles->assign("cam_7","double_press",{{"unassigned",true}}).isEmpty() &&
              f.profiles->assign("cam_7","hold_left",{{"command","timeline-zoom-out"}}).isEmpty() &&
              f.profiles->assign("cam_7","hold_right",{{"command","timeline-zoom-in"}}).isEmpty() &&
              f.profiles->save().isEmpty(),"save the explicit left and right zoom configuration");
        f.press(7,1,time+1);f.press(7,2,time+1.3,-3);f.press(7,2,time+1.4,2);f.runtime->drain();
        check(f.motion==QStringList{"timeline-zoom-out-3","timeline-zoom-in2"} && f.executed==0,
              "a reversal switches direction without a tap or a repeated hold");
        f.press(7,0,time+1.5);f.runtime->drain();
        check(f.motion.isEmpty() && f.executed==0,"release ends the explicit zoom gesture");
    }
    {
        Fixture f;
        check(f.profiles->create("Native tap and custom gestures").isEmpty() &&
              f.profiles->assign("cam_7","double_press",{{"command","savedMarkerAlias"}}).isEmpty() &&
              f.profiles->assign("cam_7","hold",{{"command","timeline-zoom"}}).isEmpty() &&
              f.profiles->save().isEmpty(),"native tap with custom hold and double press");
        const auto time=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        f.press(7,1,time-1);f.press(7,0,time-.99);f.runtime->drain();
        check(f.nativeTaps==QStringList{"cam_7"} && f.markerCalls==0,"lone tap reaches native queue once");
        f.press(7,1,time);f.press(7,0,time+.01);f.press(7,1,time+.04);f.press(7,0,time+.05);f.runtime->drain();
        check(f.nativeTaps.size()==1 && f.markerCalls==1,"double suppresses the native tap");
        f.press(7,1,time+.4);f.press(7,2,time+.7,1);f.press(7,0,time+.8);f.runtime->drain();
        check(f.nativeTaps.size()==1 && f.markerCalls==1,"dial suppresses the native tap");
    }
    {
        Fixture f;check(f.profiles->create("Reentrant flow").isEmpty() && f.configure("roll").isEmpty() && f.profiles->save().isEmpty(),"independent physical key admits same command");
        const auto switchProfile=QObject::connect(f.marker,&QAction::triggered,[&]{f.profiles->select(SpeedEditorProfile::nativeId());});
        f.press(19);f.press(19);f.runtime->drain();
        check(f.markerCalls==1 && f.mappings.isEmpty(),"command-triggered profile change invalidates remaining old-batch requests");
        QObject::disconnect(switchProfile);
    }
    {
        Fixture f;f.acquireError="fixture-native-owner-unavailable";
        check(f.profiles->create("Failed acquisition").isEmpty() && f.configure("cam_7").isEmpty() && f.profiles->save().isEmpty(),"save eligible profile while input adapter cannot acquire");
        check(f.mappings.isEmpty() && f.runtime->describe("cam_7").contains("not active") &&
            f.runtime->describe("cam_7").contains(f.acquireError),"failed physical acquisition never reports active mapping");
        f.press(7);f.runtime->drain();check(f.nativeCalls==1 && f.markerCalls==0,"failed acquisition preserves native input");
    }
    {
        Fixture f;f.workspace=false;
        check(f.profiles->create("Readiness").isEmpty() && f.configure("cam_7").isEmpty() && f.profiles->save().isEmpty(),"save before workspace ready");
        check(f.captured==0 && f.runtime->needsRefresh() && f.mappings.isEmpty(),"workspace readiness prevents hidden catalog factory work");
        f.workspace=true;f.runtime->refresh();
        check(f.mappings.size()==1 && !f.runtime->needsRefresh(),"bounded readiness refresh admits saved profile");
        f.block="text-editing";f.press(7);f.runtime->drain();
        check(f.markerCalls==0 && f.consumed==1,"text-entry block consumes admitted request without invoking action");
        f.block.clear();f.press(7);f.inputFailure="fixture-provenance-failed";f.runtime->drain();
        check(f.markerCalls==0 && f.runtime->describe("cam_7").contains("paused"),
            "native provenance failure blocks queued dispatch and reports paused input");
    }
    std::printf("speed editor command runtime failures=%d\n",failures);return failures?1:0;
}
