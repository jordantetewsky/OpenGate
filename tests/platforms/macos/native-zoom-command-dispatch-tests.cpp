// SPDX-License-Identifier: MIT
#include <QApplication>
#include <cstdio>
#include <thread>
#include "../../../src/core/nativezoomcommanddispatch.h"

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    using Dispatch=Unbound::NativeZoomCommandDispatch;using Status=Dispatch::Status;
    int failures=0,calls=0,queries=0;
    auto check=[&](bool ok,const char *name){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    const QString id="viewZoomSubZoomIn";
    QMenu menu;menu.setObjectName("native-fixture-menu");
    auto action=menu.addAction("Localized caption");action->setObjectName(id);
    QObject::connect(action,&QAction::triggered,[&]{++calls;});
    QList<Dispatch::Candidate> candidates{{action,&menu}};
    bool image=true;
    auto provider=[&]{++queries;return candidates;};
    auto owner=[](QAction *,QMenu *m){return m->objectName()=="native-fixture-menu";};
    Dispatch dispatch([&]{return image;},provider,owner);
    check(dispatch.inspect(id).status==Status::Supported && calls==0,"inspection resolves without triggering");
    check(dispatch.execute(id).status==Status::Invoked && calls==1,"exact enabled native command invokes once");
    check(!menu.isVisible(),"invocation does not open native menu");
    check(dispatch.execute("ColorTimelinePanel."+id).status==Status::Unsupported && calls==1,"qualified command cannot silently become global command");
    check(dispatch.execute("viewZoomSubZoomOUT").status==Status::Unsupported,"identity is case sensitive");
    image=false;const int before=queries;
    check(dispatch.execute(id).reason=="native-command-image-unverified" && queries==before,"unverified image prevents discovery and invocation");image=true;
    Dispatch missingValidator({},provider,owner);
    check(missingValidator.inspect(id).status==Status::Unavailable,"image validator is required");
    Dispatch productionOwner([&]{return true;},provider);
    check(productionOwner.inspect(id).status==Status::Unavailable,"generic same-ID QAction cannot impersonate native subclass");
    action->setEnabled(false);
    check(dispatch.execute(id).status==Status::Disabled && calls==1,"disabled native action does not fire");action->setEnabled(true);
    action->blockSignals(true);
    check(dispatch.execute(id).status==Status::Disabled,"blocked native signals cannot count as invocation");action->blockSignals(false);
    candidates.append({action,&menu});
    check(dispatch.execute(id).status==Status::Invoked && calls==2,"same action listed twice executes only once");
    auto duplicate=menu.addAction("Other caption");duplicate->setObjectName(id);duplicate->setEnabled(false);candidates.append({duplicate,&menu});
    check(dispatch.execute(id).status==Status::Ambiguous && calls==2,"two owners remain ambiguous even when one disabled");
    delete duplicate;candidates={{action,&menu}};
    menu.removeAction(action);
    check(dispatch.inspect(id).candidates.first().rejection=="not-menu-member","detached action is rejected");menu.addAction(action);
    menu.setProperty("unboundOwnMenu",true);
    check(dispatch.execute(id).status==Status::Unavailable,"helper-owned menu excluded");menu.setProperty("unboundOwnMenu",false);
    menu.setObjectName("OpenGate mirrored menu");
    check(dispatch.inspect(id).candidates.first().rejection=="helper-owned","helper ancestry names excluded");menu.setObjectName("native-fixture-menu");
    auto info=dispatch.inspect(id).candidates.first();
    check(info.actionName==id && info.actionClass=="QAction" && info.menuName=="native-fixture-menu" && info.member && info.native,"bounded diagnostics describe ownership without addresses");
    for(int i=0;i<12;++i)candidates.append({action,&menu});
    auto bounded=dispatch.inspect(id);
    check(bounded.candidates.size()==8 && bounded.diagnosticsTruncated && bounded.candidateCount==13,"candidate summaries are bounded");candidates={{action,&menu}};
    Dispatch::Result workerResult;const int priorQueries=queries;
    std::thread worker([&]{workerResult=dispatch.execute(id);});worker.join();
    check(workerResult.reason=="native-command-requires-gui-thread" && queries==priorQueries,"worker thread cannot query Qt objects");
    Status recursive=Status::Supported;
    const auto recursion=QObject::connect(action,&QAction::triggered,[&]{recursive=dispatch.execute(id).status;});
    check(dispatch.execute(id).status==Status::Invoked && recursive==Status::Unavailable && calls==3,"recursive trigger refused");QObject::disconnect(recursion);
    QObject::connect(action,&QAction::triggered,[&]{delete action;action=nullptr;});
    const auto deleted=dispatch.execute(id);
    check(deleted.status==Status::Invoked && !deleted.actionRetained && calls==4,"action destruction during native callback is safe");
    check(dispatch.execute(id).status==Status::Unavailable,"stale QPointer cannot execute after rebuild");
    action=menu.addAction("Rebuilt native action");action->setObjectName(id);candidates={{action,&menu}};
    QObject::connect(action,&QAction::triggered,[&]{++calls;});
    check(dispatch.execute(id).status==Status::Invoked && calls==5,"fresh action discovered after native rebuild");
    auto disposable=new Dispatch([&]{return true;},provider,owner);
    QObject::connect(action,&QAction::triggered,[&]{delete disposable;disposable=nullptr;});
    check(disposable->execute(id).status==Status::Invoked && !disposable && calls==6,"dispatcher destruction during trigger retains invocation guard safely");
    delete action;action=nullptr;
    auto out=menu.addAction("Zoom Out");out->setObjectName("viewZoomSubZoomOut");candidates={{out,&menu}};
    check(dispatch.inspect(out->objectName()).status==Status::Supported,"both bare zoom identities supported");
    Dispatch mutated([&]{return true;},provider,[](QAction *a,QMenu *m){m->removeAction(a);return true;});
    check(mutated.execute(out->objectName()).status==Status::Unavailable,"membership mutation during owner validation fails closed");
    std::printf("native zoom command dispatch failures=%d\n",failures);return failures ? 1:0;
}
