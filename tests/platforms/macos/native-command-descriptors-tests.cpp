// SPDX-License-Identifier: MIT
#include "../../../src/core/nativecommanddescriptors.h"
#include <QStandardItemModel>
#include <cstdio>
#include <thread>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    using Capture=Unbound::NativeCommandDescriptors;
    using Identity=Unbound::NativeCommandIdentity::Snapshot;
    int failures=0,created=0,destroyed=0,loaded=0;
    const auto check=[&](bool pass,const char *message){if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    QPointer<QDialog> temporary;
    const auto factory=[&](QString &)->QDialog *{
        ++created;auto dialog=new QDialog;temporary=dialog;
        QObject::connect(dialog,&QObject::destroyed,[&]{++destroyed;});
        new QStandardItemModel(dialog);return dialog;
    };
    const auto loader=[&](QAbstractItemModel *){
        ++loaded;Identity result;
        result.commands.insert("savedAlias",{"savedAlias","markAddMarker",{{},"Application"}});
        result.commands.insert("EditTimeline.savedAlias",{"EditTimeline.savedAlias","markAddMarker",{"EditTimeline","Edit Timeline"}});
        return result;
    };
    const auto source=[](QWidget *editor){return editor->findChild<QAbstractItemModel *>();};
    Capture startup({},loader,[]{return QList<QPointer<QDialog>>{};},source);
    const auto early=startup.capture({"controlClipPrev","editUndo","EditTimeline.savedAlias"});
    check(early.status==Capture::Status::Ready && early.commands.size()==2 &&
          early.commands.value("controlClipPrev").nativeId=="controlClipPrev" &&
          early.missing.contains("EditTimeline.savedAlias") && loaded==0 && created==0,
          "startup resolves plain menu IDs without creating an editor or guessing qualified commands");
    Capture runtime;
    check(runtime.capture({"editM2SplitClip"}).commands.value("editM2SplitClip").nativeId=="editM2SplitClip",
          "the default runtime lookup is usable before the native editor exists");
    Capture capture(factory,loader,[]{return QList<QPointer<QDialog>>{};},source);
    auto result=capture.capture({"savedAlias","EditTimeline.savedAlias","unknown"});
    check(result.status==Capture::Status::Ready && created==1 && destroyed==1 && !temporary,"temporary initialized editor is released after capture");
    check(result.commands.value("savedAlias").nativeId=="markAddMarker" &&
        result.commands.value("EditTimeline.savedAlias").context.id=="EditTimeline" && result.missing==QSet<QString>{"unknown"},
        "copied descriptors preserve alias/context and unknown saved IDs stay missing");
    const int before=created;
    check(capture.capture({}).status==Capture::Status::Ready && created==before,"native profile needs no hidden factory");
    check(capture.capture({QString()}).status==Capture::Status::InvalidRequest && created==before,"invalid request cannot construct native editor");
    QDialog borrowed;auto model=new QStandardItemModel(&borrowed);model->appendRow(new QStandardItem("unsaved fixture"));
    Capture reuse(factory,loader,[&]{return QList<QPointer<QDialog>>{&borrowed};},source);
    result=reuse.capture({"savedAlias"});
    check(result.status==Capture::Status::Ready && created==before && model->index(0,0).data().toString()=="unsaved fixture" && !borrowed.isVisible(),
        "borrowed editor is not shown, edited, replaced or destroyed");
    Capture::Snapshot workerResult;const int beforeLoad=loaded;
    std::thread worker([&]{workerResult=reuse.capture({"savedAlias"});});worker.join();
    check(workerResult.status==Capture::Status::WrongThread && loaded==beforeLoad,"worker never accesses native models");
    Capture unavailable([](QString &error)->QDialog *{error="project-not-ready";return nullptr;},loader,[]{return QList<QPointer<QDialog>>{};},source);
    result=unavailable.capture({"savedAlias"});
    check(result.status==Capture::Status::Unavailable && result.retryable && result.reason=="project-not-ready","factory readiness reason is retained for bounded lifecycle retry");
    Capture noModel(factory,[](QAbstractItemModel *){return Identity{{},"native-model-unavailable"};},[]{return QList<QPointer<QDialog>>{};},source);
    result=noModel.capture({"savedAlias"});
    check(result.retryable && result.reason=="native-model-unavailable" && created==destroyed,"failed temporary capture releases its editor");
    QDialog second;
    Capture ambiguous(factory,loader,[&]{return QList<QPointer<QDialog>>{&borrowed,&second};},source);
    check(ambiguous.capture({"savedAlias"}).reason=="native-command-editor-ambiguous","multiple editors never produce a guessed descriptor map");
    std::printf("native command descriptors failures=%d\n",failures);return failures?1:0;
}
