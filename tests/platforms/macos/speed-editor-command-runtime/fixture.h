// SPDX-License-Identifier: MIT
#pragma once
#include "detector.h"
namespace {
using Runtime=Unbound::SpeedEditorCommandRuntime;
using Dispatch=Unbound::NativeCommandDispatch;
struct Fixture {
    QTemporaryDir directory;
    std::shared_ptr<Unbound::SpeedEditorProfiles> profiles=std::make_shared<Unbound::SpeedEditorProfiles>(directory.path()+"/profiles.json");
    QMenu menu;
    QAction *marker=menu.addAction("Translated marker"),*other=menu.addAction("Other translated command");
    QList<Runtime::Mapping> mappings;
    QList<Runtime::Request> ready;
    int consumed=0,nativeCalls=0,markerCalls=0,otherCalls=0,acquired=0,released=0,captured=0,executed=0;
    quint64 epoch=1;
    QString acquireError,block,inputFailure;
    bool workspace=true;
    int contextCalls=0,contextReads=0;
    QSet<QString> capturedIds;
    QSet<QString> pendingIds;
    QStringList contextualInvocations;
    Unbound::SpeedEditorRuntimeCommands::Context context{{"EditTimeline"},"timeline-owner",{}};
    std::function<void()> onCapture,onContext,onInspect;
    Dispatch dispatch;
    std::unique_ptr<Runtime> runtime;
    QList<std::shared_ptr<Detector>> detectors;
    Fixture(bool gestures=false,bool contextual=false):dispatch([]{return true;},[this]{return QList<Dispatch::Candidate>{{marker,&menu},{other,&menu}};},
        [this](QAction *,QMenu *owner){return owner==&menu;}) {
        marker->setObjectName("markAddMarker");other->setObjectName("someOtherAction");
        QObject::connect(marker,&QAction::triggered,[this]{++markerCalls;});
        QObject::connect(other,&QAction::triggered,[this]{++otherCalls;});
        Runtime::Port port;
        port.controls={{"cam_7",7,31},{"roll",19,43},{"close_up",4,311}};
        if(gestures)port.gestures=[this](bool doubles,Unbound::SpeedEditorGestureSession::Emit emitGesture) {
            auto detector=std::make_shared<Detector>(doubles,std::move(emitGesture));detectors.append(detector);return detector;
        };
        port.acquire=[this]{++acquired;return acquireError;};
        port.publish=[this](const QList<Runtime::Mapping> &next){mappings=next;++epoch;};
        port.takeReady=[this]{const auto next=ready;ready.clear();return next;};
        port.invalidateInput=[this]{++epoch;ready.clear();};
        port.requestCurrent=[this](const auto &request){return request.epoch==epoch;};
        port.release=[this]{++released;return true;};
        port.inputFailure=[this]{return inputFailure;};
        port.capture=[this](const QSet<QString> &ids){
            ++captured;capturedIds=ids;if(const auto callback=onCapture)callback();Unbound::NativeCommandDescriptors::Snapshot out;
            out.status=Unbound::NativeCommandDescriptors::Status::Ready;
            for(const auto &id:ids) {
                if(pendingIds.contains(id)){out.missing.insert(id);continue;}
                if(id=="savedMarkerAlias")out.commands.insert(id,{id,"markAddMarker",{}});
                else if(id=="someOtherAction")out.commands.insert(id,{id,id,{}});
                else if(id=="EditTimeline.sharedAction")out.commands.insert(id,{id,"sharedAction",{"EditTimeline","Edit Timeline"},7,-1});
                else if(id=="ColorNodes.sharedAction")out.commands.insert(id,{id,"sharedAction",{"ColorNodes","Color Nodes"},8,-1});
                else out.missing.insert(id);
            }
            return out;
        };
        port.inspect=[this](const auto &command){if(const auto callback=onInspect)callback();return dispatch.inspect(command);};
        port.execute=[this](const auto &command){++executed;return dispatch.execute(command);};
        if(contextual) {
            port.supports=[](const auto &command){return Dispatch::supports(command) ||
                (command.nativeId=="sharedAction" && !command.context.id.isEmpty());};
            port.contexts=[this]{++contextReads;if(const auto callback=onContext)callback();return context;};
            port.execute=[this](const auto &command) {
                ++executed;if(command.context.id.isEmpty())return dispatch.execute(command);
                Dispatch::Result result;
                if(!context.valid() || !context.ids.contains(command.context.id)) {
                    result.status=Dispatch::Status::Unavailable;result.reason="wrong-native-context";return result;
                }
                ++contextCalls;contextualInvocations.append(command.id);result.status=Dispatch::Status::Invoked;return result;
            };
        }
        port.blocked=[this]{return block;};port.workspaceReady=[this]{return workspace;};
        runtime=std::make_unique<Runtime>(profiles,std::move(port));runtime->refresh();
    }
    QString configure(const QString &key,const QString &command="savedMarkerAlias") {
        auto error=profiles->assign(key,"press",{{"command",command}});if(!error.isEmpty())return error;
        for(const auto &gesture:Unbound::SpeedEditorProfile::gestures("actions"))if(gesture!="press") {
            error=profiles->assign(key,gesture,{{"unassigned",true}});if(!error.isEmpty())return error;
        }
        return {};
    }
    void changeContext(Unbound::SpeedEditorRuntimeCommands::Context next) {
        context=std::move(next);runtime->invalidateInputContext();
    }
    void press(int logicalKey,bool down=true) {
        for(const auto &mapping:mappings)if(mapping.logicalKey==logicalKey) {
            ++consumed;ready.append({mapping.token,logicalKey,1,epoch,down});return;
        }
        ++nativeCalls;
    }
};
}
