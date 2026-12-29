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
                                  !control.operation && !control.pressOnly,control.pressOnly});
        port.acquire=[this] {
            const auto result=routing.acquire();
            return result.ok?QString():QString::fromLatin1(result.reason);
        };
        port.publish=[this](const QList<SpeedEditorCommandRuntime::Mapping> &mappings) {
            std::vector<SpeedEditorNativeRouting::Mapping> native;
            native.reserve(std::size_t(mappings.size()));
            for(const auto &mapping:mappings)native.push_back({mapping.logicalKey,mapping.selector,mapping.token,mapping.left,mapping.right});
            routing.publish(std::move(native));
        };
        port.takeReady=[this] {
            QList<SpeedEditorCommandRuntime::Request> requests;
            for(const auto &request:routing.takeReady())
                requests.append({request.token,request.logicalKey,quintptr(request.device),request.epoch,request.value,request.time,request.steps});
            return requests;
        };
        port.release=[this] {return routing.release();};
        port.inputFailure=[this] {return QString::fromLatin1(routing.failure());};
        port.capture=[](const QSet<QString> &ids) {return NativeCommandDescriptors{}.capture(ids);};
        port.inspect=[this](const NativeCommandIdentity::Command &command) {return dispatch.inspect(command);};
        port.execute=[this](const NativeCommandIdentity::Command &command) {return dispatch.execute(command);};
        port.nativeTap=MacSpeedEditorKeyboardDelivery::nativeTap;
        port.openMarker=[this] {
            return openMarker?openMarker():std::function<void(bool)>{};
        };
        port.workspaceReady=[] {return resolveMainWindow()!=nullptr;};
        port.motion=[this](const QString &id,int steps,bool finish) {
            if(finish)zoomTarget=nullptr;
            if(SpeedEditorDialCommands::zoom(id))return zoom(id,steps);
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
    QString prepareKeyboardJog() {const auto result=routing.acquire();return result.ok?QString():QString::fromLatin1(result.reason);}
    std::function<std::function<void(bool)>()> openMarker;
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
    QString zoom(const QString &id,int steps) {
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
        const int magnitude=qAbs(qBound(-30,steps,30));
        const bool inward=id==SpeedEditorDialCommands::zoomIn ||
                          (id==SpeedEditorDialCommands::zoomBoth && steps>0);
        const auto center=zoomTarget->mapToGlobal(zoomTarget->rect().center());
        NativeTimelineZoom::deliver(*zoomTarget,center,(inward?1:-1)*magnitude*4);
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
