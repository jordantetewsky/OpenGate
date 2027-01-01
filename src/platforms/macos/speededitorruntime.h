// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorphysicalinput.h"
#include "speededitorkeyboarddelivery.h"
#include "../../core/speededitorcommandruntime.h"
#include "../../core/pagecontext.h"
#include "trackpadresolvecontext.h"
#include "speededitorclipmotion.h"
#include "nativetimelinezoom.h"
#include "../../core/trackpadpreferences.h"

namespace Unbound {
// Supplies macOS native input/identity ports to the shared runtime coordinator.
// Owns adapter lifetime and retries discovery on workspace readiness events.
class SpeedEditorRuntime : public QObject {
public:
    explicit SpeedEditorRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,QObject *parent=nullptr,
                                std::shared_ptr<TrackpadPreferences> preferences={})
        :QObject(parent),trackpad(std::move(preferences)),
         dispatch([] {return MacNativeImageVerification::supportedImage().valid;}) {
        SpeedEditorCommandRuntime::Port port;
        SpeedEditorPhysicalInput::connect(port,routing);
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
            if(!trackpad)return clipMotion.apply(id,steps,finish);
            return clipMotion.apply(id,steps,finish,trackpad->value().clipMoveFollow);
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
    SpeedEditorPrecision &wheelPrecision() const {return runtime->wheelPrecision();}
    bool wheelActive() const {return runtime->wheelPrecision().current()!=SpeedEditorPrecision::Operation::Jog || routing.jogging();}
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
    std::shared_ptr<TrackpadPreferences> trackpad;
    NativeCommandDispatch dispatch;
    SpeedEditorCommandRuntime *runtime=nullptr;
    QTimer readiness;
};
}
