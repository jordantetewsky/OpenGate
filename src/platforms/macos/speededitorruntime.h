// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativerouting.h"
#include "../../core/speededitorcommandruntime.h"
#include "../../core/pagecontext.h"

namespace Unbound {
// Supplies macOS native input/identity ports to the shared runtime coordinator.
// Owns adapter lifetime and retries discovery on workspace readiness events.
class SpeedEditorRuntime : public QObject {
public:
    explicit SpeedEditorRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,QObject *parent=nullptr)
        :QObject(parent),dispatch([] {return MacNativeImageVerification::supportedImage().valid;}) {
        SpeedEditorCommandRuntime::Port port;
        for(const auto &control:SpeedEditorNativeRouting::descriptors())
            port.controls.append({QString::fromLatin1(control.key),control.logicalKey,control.selector});
        port.acquire=[this] {
            const auto result=routing.acquire();
            return result.ok?QString():QString::fromLatin1(result.reason);
        };
        port.publish=[this](const QList<SpeedEditorCommandRuntime::Mapping> &mappings) {
            std::vector<SpeedEditorNativeRouting::Mapping> native;
            native.reserve(std::size_t(mappings.size()));
            for(const auto &mapping:mappings)native.push_back({mapping.logicalKey,mapping.selector,mapping.token});
            routing.publish(std::move(native));
        };
        port.takeReady=[this] {
            QList<SpeedEditorCommandRuntime::Request> requests;
            for(const auto &request:routing.takeReady())
                requests.append({request.token,request.logicalKey,quintptr(request.device),request.epoch});
            return requests;
        };
        port.release=[this] {return routing.release();};
        port.inputFailure=[this] {return QString::fromLatin1(routing.failure());};
        port.capture=[](const QSet<QString> &ids) {return NativeCommandDescriptors{}.capture(ids);};
        port.inspect=[this](const NativeCommandIdentity::Command &command) {return dispatch.inspect(command);};
        port.execute=[this](const NativeCommandIdentity::Command &command) {return dispatch.execute(command);};
        port.workspaceReady=[] {return resolveMainWindow()!=nullptr;};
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
    SpeedEditorNativeRouting routing;
    NativeCommandDispatch dispatch;
    SpeedEditorCommandRuntime *runtime=nullptr;
    QTimer readiness;
};
}
