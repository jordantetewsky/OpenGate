// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativerouting.h"
#include "speededitorkeyboarddelivery.h"
#include "../../core/speededitorcommandruntime.h"
#include "../../core/pagecontext.h"
#include "trackpadresolvecontext.h"
#include "speededitorclipmotion.h"
#include "nativetimelinezoom.h"

namespace Unbound {
// Supplies macOS native input/identity ports to the shared runtime coordinator.
// Owns adapter lifetime and retries discovery on workspace readiness events.
class SpeedEditorRuntime : public QObject {
public:
    explicit SpeedEditorRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,QObject *parent=nullptr)
        :QObject(parent),dispatch([] {return MacNativeImageVerification::supportedImage().valid;}) {
        SpeedEditorCommandRuntime::Port port;
        for(const auto &control:speedEditorPhysicalKeys)
            port.controls.append({QString::fromLatin1(control.key),control.logicalKey,control.selector,
                                  control.supportsNativeTap()});
        // Mode selection remains native. Only the verified dial payload
        // for the selected mode enters an assigned direction.
        port.controls.append({"dial",0,0,false});
        port.controls.append({"shtl",28,0,false});
        port.controls.append({"jog",29,0,false});
        port.controls.append({"scrl",30,0,false});
        port.acquire=[this] {
            const auto result=routing.acquire();
            return result.ok?QString():QString::fromLatin1(result.reason);
        };
        port.publish=[this](const QList<SpeedEditorCommandRuntime::Mapping> &mappings) {
            std::vector<SpeedEditorNativeRouting::Mapping> native;
            native.reserve(std::size_t(mappings.size()));
            for(const auto &mapping:mappings) {
                SpeedEditorNativeRouting::Mapping item{mapping.logicalKey,mapping.selector,mapping.token,mapping.left,mapping.right};
                item.mode=mapping.mode;
                item.modifier=mapping.modifier;
                item.dialPartners.assign(mapping.dialPartners.begin(),mapping.dialPartners.end());
                native.push_back(item);
            }
            routing.publish(std::move(native));
        };
        port.takeReady=[this] {
            QList<SpeedEditorCommandRuntime::Request> requests;
            for(const auto &request:routing.takeReady())
                requests.append({request.token,request.logicalKey,quintptr(request.device),request.epoch,request.value,request.time,request.steps,request.mode});
            return requests;
        };
        port.release=[this] {return routing.release();};
        port.inputFailure=[this] {return QString::fromLatin1(routing.failure());};
        port.capture=[](const QSet<QString> &ids) {return NativeCommandDescriptors{}.capture(ids);};
        port.inspect=[this](const NativeCommandIdentity::Command &command) {return dispatch.inspect(command);};
        port.execute=[this](const NativeCommandIdentity::Command &command) {
            if((command.nativeId=="timelineSplitClip" || command.nativeId=="timelineSelectClipsForwardSelectAllAfter" ||
                command.nativeId=="timelineSelectClipsBackwardSelectAllBefore") && !activeTimeline()) {
                NativeCommandDispatch::Result result;
                result.reason="Focus one Edit timeline.";
                return result;
            }
            return dispatch.execute(command);
        };
        port.nativeTap=MacSpeedEditorKeyboardDelivery::nativeTap;
        port.openColor=[this](const QString &id) {
            return openColor?openColor(id):SpeedEditorCommandRuntime::ColorWheel{};
        };
        port.workspaceReady=[] {return resolveMainWindow()!=nullptr;};
        port.jogging=[this]{return routing.jogging();};
        port.motion=[this](const QString &id,int steps,bool finish) {
            if(SpeedEditorDialCommands::zoom(id))return zoom(id,steps,finish);
            if(finish && id.isEmpty())zoom({},0,true);
            return clipMotion.apply(id,steps,finish);
        };
        port.contexts=[this] {
            const auto page=context.page();
            const auto panel=context.panel();
            if(page=="edit" && panel=="timeline")return QStringList{"EditTimeline"};
            if(page=="fairlight" && panel=="timeline")return QStringList{"FairlightTimeline"};
            if(page=="cut" && panel=="timeline")return QStringList{"FirstCutTimeline"};
            if(panel=="media-pool")return QStringList{"MediaPool"};
            if(panel=="viewer" && page=="edit")return QStringList{"Viewer"};
            return QStringList{};
        };
        runtime=new SpeedEditorCommandRuntime(std::move(profiles),std::move(port),this);
        readiness.setSingleShot(true);readiness.setInterval(250);
        connect(&readiness,&QTimer::timeout,this,[this] {if(runtime->needsRefresh())runtime->refresh();});
        if(qApp) {
            qApp->installEventFilter(this);
            connect(qApp,&QCoreApplication::aboutToQuit,this,[this] {readiness.stop();runtime->stop();});
        }
    }
    ~SpeedEditorRuntime() override {
        if(qApp)qApp->removeEventFilter(this);
        // Delete the coordinator before its port's captured adapter members.
        delete runtime;runtime=nullptr;
    }
    QString describe(const QString &key) const {return runtime->describe(key);}
    GestureSpeed::Action gestureSpeedAction() const {return runtime->gestureSpeedAction();}
    QGraphicsView *activeTimeline() {
        if(context.page()!="edit")return nullptr;
        const auto views=context.activeViews();
        return views.size()==1?views.first():nullptr;
    }
    QString keyboardZoom(int steps,bool finish) {
        return zoom(SpeedEditorDialCommands::zoomBoth,steps,finish);
    }
    QString prepareKeyboardJog() {const auto result=routing.acquire();return result.ok?QString():QString::fromLatin1(result.reason);}
    std::function<SpeedEditorCommandRuntime::ColorWheel(const QString &)> openColor;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(!runtime->needsRefresh())return false;
        if(event->type()==QEvent::ApplicationActivate ||
           (event->type()==QEvent::Show && (object->objectName()=="UiMainWindow" ||
             object->objectName().startsWith("WStackPage_")))) {
            if(!readiness.isActive())readiness.start();
        }
        return false;
    }
private:
    QPointer<QWidget> zoomTarget;
    NativeTimelineZoom::Motion zoomMotionState;
    QString zoom(const QString &id,int steps,bool finish) {
        const auto error=steps?zoomMotion(id,steps):QString{};
        if(finish) {
            zoomTarget=nullptr;
            zoomMotionState.reset();
        }
        return error;
    }
    QString zoomMotion(const QString &id,int steps) {
        if(context.page()!="edit")return "Open the Edit timeline to zoom.";
        if(!zoomTarget) {
            QWidget *candidate=nullptr;
            for(auto *view:context.zoomViews()) {
                if(!view->isVisible())continue;
                auto *surface=TimelineContentViewport::displayFor(view);
                if(!surface || !surface->isVisible())continue;
                if(candidate)return "Focus one timeline to zoom.";
                candidate=surface;
            }
            zoomTarget=candidate;
        }
        if(!zoomTarget || !zoomTarget->isVisible())return "Focus the timeline to zoom.";
        const bool inward=id==SpeedEditorDialCommands::zoomIn ||
                          (id==SpeedEditorDialCommands::zoomBoth && steps>0);
        const auto center=zoomTarget->mapToGlobal(zoomTarget->rect().center());
        const auto anchor=zoomTarget->rect().contains(zoomTarget->mapFromGlobal(QCursor::pos()))?QCursor::pos():center;
        const int magnitude=qAbs(qBound(-256,steps,256));
        zoomMotionState.dial(*zoomTarget,anchor,inward?magnitude:-magnitude);
        return {};
    }
    SpeedEditorNativeRouting routing;
    TrackpadResolveContext context;
    SpeedEditorClipMotion clipMotion;
    NativeCommandDispatch dispatch;
    SpeedEditorCommandRuntime *runtime=nullptr;
    QTimer readiness;
};
}
