// SPDX-License-Identifier: MIT
#include <QApplication>
#include <cstdio>
#include <thread>
#include "../../../src/core/nativecommanddispatch.h"
#include "../../../src/platforms/macos/trackpadframejog.h"
#include "../../../src/platforms/macos/trackpadcommandrouter.h"

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    using Dispatch=Unbound::NativeCommandDispatch;using Status=Dispatch::Status;
    int failures=0,calls=0,queries=0;
    auto check=[&](bool ok,const char *name){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    const QString id="viewZoomSubZoomIn";
    const Dispatch::Command command{id,id,{{},"Application"}};
    QMenu menu;menu.setObjectName("native-fixture-menu");
    auto action=menu.addAction("Localized caption");action->setObjectName(id);
    QObject::connect(action,&QAction::triggered,[&]{++calls;});
    QList<Dispatch::Candidate> candidates{{action,&menu}};
    bool image=true;
    auto provider=[&]{++queries;return candidates;};
    auto owner=[](QAction *,QMenu *m){return m->objectName()=="native-fixture-menu";};
    Dispatch dispatch([&]{return image;},provider,owner);
    check(dispatch.inspect(command).status==Status::Supported && calls==0,"inspection resolves without triggering");
    check(dispatch.execute(command).status==Status::Invoked && calls==1,"exact enabled native command invokes once");
    check(!menu.isVisible(),"invocation does not open native menu");
    check(dispatch.execute({"ColorTimelinePanel."+id,id,{"ColorTimelinePanel","Color Timeline Panel"}}).status==Status::Unsupported && calls==1,"qualified command cannot silently become global command");
    check(dispatch.execute({"viewZoomSubZoomOUT","viewZoomSubZoomOUT",{}}).status==Status::Unavailable,"identity is case sensitive");
    image=false;const int before=queries;
    check(dispatch.execute(command).reason=="native-command-image-unverified" && queries==before,"unverified image prevents discovery and invocation");image=true;
    Dispatch missingValidator({},provider,owner);
    check(missingValidator.inspect(command).status==Status::Unavailable,"image validator is required");
    Dispatch productionOwner([&]{return true;},provider);
    check(productionOwner.inspect(command).status==Status::Unavailable,"generic same-ID QAction cannot impersonate native subclass");
    action->setEnabled(false);
    check(dispatch.execute(command).status==Status::Disabled && calls==1,"disabled native action does not fire");action->setEnabled(true);
    action->blockSignals(true);
    check(dispatch.execute(command).status==Status::Disabled,"blocked native signals cannot count as invocation");action->blockSignals(false);
    candidates.append({action,&menu});
    check(dispatch.execute(command).status==Status::Invoked && calls==2,"same action listed twice executes only once");
    auto duplicate=menu.addAction("Other caption");duplicate->setObjectName(id);duplicate->setEnabled(false);candidates.append({duplicate,&menu});
    check(dispatch.execute(command).status==Status::Ambiguous && calls==2,"two owners remain ambiguous even when one disabled");
    delete duplicate;candidates={{action,&menu}};
    menu.removeAction(action);
    check(dispatch.inspect(command).candidates.first().rejection=="not-menu-member","detached action is rejected");menu.addAction(action);
    menu.setProperty("unboundOwnMenu",true);
    check(dispatch.execute(command).status==Status::Unavailable,"helper-owned menu excluded");menu.setProperty("unboundOwnMenu",false);
    menu.setObjectName("OpenGate mirrored menu");
    check(dispatch.inspect(command).candidates.first().rejection=="helper-owned","helper ancestry names excluded");menu.setObjectName("native-fixture-menu");
    auto info=dispatch.inspect(command).candidates.first();
    check(info.actionName==id && info.actionClass=="QAction" && info.menuName=="native-fixture-menu" && info.member && info.native,"bounded diagnostics describe ownership without addresses");
    for(int i=0;i<12;++i)candidates.append({action,&menu});
    auto bounded=dispatch.inspect(command);
    check(bounded.candidates.size()==8 && bounded.diagnosticsTruncated && bounded.candidateCount==13,"candidate summaries are bounded");candidates={{action,&menu}};
    Dispatch::Result workerResult;const int priorQueries=queries;
    std::thread worker([&]{workerResult=dispatch.execute(command);});worker.join();
    check(workerResult.reason=="native-command-requires-gui-thread" && queries==priorQueries,"worker thread cannot query Qt objects");
    Status recursive=Status::Supported;
    const auto recursion=QObject::connect(action,&QAction::triggered,[&]{recursive=dispatch.execute(command).status;});
    check(dispatch.execute(command).status==Status::Invoked && recursive==Status::Unavailable && calls==3,"recursive trigger refused");QObject::disconnect(recursion);
    QObject::connect(action,&QAction::triggered,[&]{delete action;action=nullptr;});
    const auto deleted=dispatch.execute(command);
    check(deleted.status==Status::Invoked && !deleted.actionRetained && calls==4,"action destruction during native callback is safe");
    check(dispatch.execute(command).status==Status::Unavailable,"stale QPointer cannot execute after rebuild");
    action=menu.addAction("Rebuilt native action");action->setObjectName(id);candidates={{action,&menu}};
    QObject::connect(action,&QAction::triggered,[&]{++calls;});
    check(dispatch.execute(command).status==Status::Invoked && calls==5,"fresh action discovered after native rebuild");
    auto disposable=new Dispatch([&]{return true;},provider,owner);
    QObject::connect(action,&QAction::triggered,[&]{delete disposable;disposable=nullptr;});
    check(disposable->execute(command).status==Status::Invoked && !disposable && calls==6,"dispatcher destruction during trigger retains invocation guard safely");
    delete action;action=nullptr;
    auto out=menu.addAction("Zoom Out");out->setObjectName("viewZoomSubZoomOut");candidates={{out,&menu}};
    check(dispatch.inspect({out->objectName(),out->objectName(),{}}).status==Status::Supported,"both bare zoom identities supported");
    Dispatch mutated([&]{return true;},provider,[](QAction *a,QMenu *m){m->removeAction(a);return true;});
    check(mutated.execute({out->objectName(),out->objectName(),{}}).status==Status::Unavailable,"membership mutation during owner validation fails closed");
    auto mark=menu.addAction("Translated marker caption");mark->setObjectName("markAddMarker");candidates={{mark,&menu}};
    int markerCalls=0;QObject::connect(mark,&QAction::triggered,[&]{++markerCalls;});
    check(dispatch.execute({"markAddMarker","markAddMarker",{}}).status==Status::Invoked && markerCalls==1,
        "any verified native Application menu command can dispatch without a zoom whitelist");
    check(dispatch.execute({"persistedMarkerAlias","markAddMarker",{}}).status==Status::Invoked && markerCalls==2,
        "native catalog alias resolves through separately preserved base action identity");
    check(dispatch.execute({"EditTimeline.persistedMarkerAlias","markAddMarker",{"EditTimeline","Edit Timeline"}}).status==Status::Unsupported && markerCalls==2,
        "qualified alias cannot fall through to same underlying global action");
    check(dispatch.execute({}).reason=="unverified-native-command-descriptor","absent catalog descriptor cannot dispatch");
    {
        using Router=Unbound::TrackpadCommandRouter;
        const QString saved="editM2SplitClip";
        const QJsonObject binding{{"type","command"},{"id",saved},{"label","Split Clips"},{"repeat",false}};
        const QJsonObject down{{"down",binding}};
        const QJsonObject layers{{"edit:timeline:default",down},{"edit:timeline:selected",down}};
        auto *split=menu.addAction("Split Clips");
        split->setObjectName("timelineSplitClip");
        candidates={{split,&menu}};
        int splits=0;
        QObject::connect(split,&QAction::triggered,[&]{++splits;});
        for(const auto &scope:layers.keys()) {
            Unbound::TrackpadGestureSession gesture;
            gesture.begin({{"three",layers}},3,scope);
            const auto route=gesture.resolve("down",1.);
            const auto target=Router::commandTarget({route.id,route.id,{}},scope);
            const int beforeSplit=splits;
            check(route.kind==Router::Route::Command && target.id==saved &&
                  dispatch.execute(target).status==Status::Invoked && splits==beforeSplit+1,
                  "three-finger down invokes Edit Split Clips once with the saved ID");
            check(gesture.resolve("down",1.2).kind==Router::Route::None,"continued motion does not repeat Split Clips");
            split->setEnabled(false);
            check(dispatch.execute(target).status==Status::Disabled && splits==beforeSplit+1,
                  "disabled Split Clips stays disabled");
            split->setEnabled(true);
        }
        check(Router::commandTarget({saved,saved,{}},"cut:timeline:default").nativeId==saved,
              "Cut keeps its original command");
        check(!Dispatch::supports(Router::commandTarget({saved,saved,{"EditTimeline","Edit"}},"edit:timeline:default")),
              "qualified commands cannot escape their original context");
    }
    auto forward=menu.addAction("Forward");
    auto reverse=menu.addAction("Reverse");
    forward->setObjectName("controlStepForward");
    reverse->setObjectName("controlStepReverse");
    candidates={{forward,&menu},{reverse,&menu}};
    int frames=0;
    QObject::connect(forward,&QAction::triggered,[&]{++frames;});
    QObject::connect(reverse,&QAction::triggered,[&]{--frames;});
    Unbound::TrackpadFrameJog jog(dispatch);
    const int initialQueries=queries;
    check(jog.move(5).isEmpty() && jog.move(-3).isEmpty() && frames==2 && queries==initialQueries+2,
          "jog emits one step per frame and resolves each direction once per gesture");
    forward->setEnabled(false);
    check(!jog.move(1).isEmpty() && frames==2,"disabled frame action stops a retained jog");
    menu.removeAction(reverse);
    check(!jog.move(-1).isEmpty() && frames==2,"removed frame action cannot be replayed");
    std::printf("native command dispatch failures=%d\n",failures);return failures ? 1:0;
}
