// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorreportrouting.h"
#include "speededitornativegestures.h"
#include "nativecontextdispatch.h"
#include "../../core/speededitorcommandruntime.h"
#include "../../core/pagecontext.h"
#include "speededitormonitoradapter.h"

namespace Unbound {
// Supplies macOS native input/identity ports to the shared runtime coordinator.
// Owns adapter lifetime and retries discovery on workspace readiness events.
class SpeedEditorRuntime : public QObject {
public:
    explicit SpeedEditorRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,QObject *parent=nullptr)
        :QObject(parent),dispatch([] {return MacNativeImageVerification::supportedImage().valid;}),profiles(std::move(profiles)) {
        SpeedEditorCommandRuntime::Port port;
        port.wholeReportRouting=true;
        port.gestures=SpeedEditorNativeGestures::create;
        for(const auto &control:SpeedEditorPhysicalKeys::inventory)
            port.controls.append({QString::fromLatin1(control.key),control.rawKey,0});
        port.controls.append({"dial",0,0});
        // Register the shared callback before a device connects, including while
        // Native is selected. Profile switches then only publish configuration.
        const auto startup=routing.acquire();
        if(!startup.ok)logEvent("speed-editor.runtime.report-adapter",{{"reason",startup.reason}});
        port.acquire=[this] {
            const auto result=routing.acquire();
            return result.ok?QString():QString::fromLatin1(result.reason);
        };
        port.publish=[this](const QList<SpeedEditorCommandRuntime::Mapping> &mappings) {
            std::vector<SpeedEditorReportRouting::Mapping> native;
            native.reserve(std::size_t(mappings.size()));
            quint64 wheel=0;
            for(const auto &mapping:mappings) {
                if(!mapping.logicalKey){wheel=mapping.token;continue;}
                using Role=SpeedEditorRuntimeBindings::Role;
                using RawRole=SpeedEditorReportFilter::Role;
                const auto role=mapping.role==Role::Modifier?RawRole::Modifier:
                    mapping.role==Role::Mode?RawRole::Mode:RawRole::Actions;
                native.push_back({std::uint16_t(mapping.logicalKey),mapping.token,role,mapping.heldWheel});
            }
            routing.publish(native,wheel);
        };
        port.takeReady=[this] {
            QList<SpeedEditorCommandRuntime::Request> requests;
            for(const auto &ready:routing.takeReady()) {
                const auto &input=ready.input;
                SpeedEditorCommandRuntime::Request request;
                request.token=input.token;request.logicalKey=input.rawKey;
                request.device=quintptr(input.deviceGeneration);request.epoch=input.epoch;request.pressed=input.pressed;
                request.pressSequence=input.pressSequence;request.wheel=input.kind==SpeedEditorReportFilter::Kind::Wheel;
                request.wheelRevision=input.wheelRevision;
                request.wheelUnits=input.wheelUnits;request.jogScale=ready.jogScale;
                for(std::size_t i=0;i<input.modifierCount;++i)
                    if(const auto key=SpeedEditorPhysicalKeys::find(input.heldModifiers[i]))request.modifiers.append(QString::fromLatin1(key->key));
                requests.append(request);
            }
            return requests;
        };
        port.requestCurrent=[this](const SpeedEditorCommandRuntime::Request &request) {
            SpeedEditorReportRouting::Ready ready;
            ready.input.token=request.token;ready.input.rawKey=std::uint16_t(request.logicalKey);
            ready.input.deviceGeneration=request.device;ready.input.epoch=request.epoch;
            ready.input.kind=request.wheel?SpeedEditorReportFilter::Kind::Wheel:SpeedEditorReportFilter::Kind::Button;
            ready.input.wheelRevision=request.wheelRevision;
            return routing.current(ready);
        };
        port.release=[this] {return routing.release();};
        port.inputFailure=[this] {return QString::fromLatin1(routing.failure());};
        port.inputStatus=[this] {
            const QByteArray status(routing.status());
            if(status=="reconnect-speed-editor-to-register-input")
                return QString("Reconnect the Speed Editor once to activate its saved mappings in this Resolve session.");
            if(status=="waiting-for-neutral-speed-editor-input")
                return QString("Release the Speed Editor buttons to activate its saved mappings.");
            return QString();
        };
        port.capture=[](const QSet<QString> &ids) {return NativeCommandDescriptors{}.capture(ids);};
        port.supports=[](const NativeCommandIdentity::Command &command) {
            return command.context.id.isEmpty()?NativeCommandDispatch::supports(command):MacNativeContextDispatch::supports(command);
        };
        port.contexts=[this] {
            const auto native=contextDispatch.context();
            return SpeedEditorRuntimeCommands::Context{native.priority,native.fingerprint,native.reason};
        };
        port.inspect=[this](const NativeCommandIdentity::Command &command) {
            return command.context.id.isEmpty()?dispatch.inspect(command):contextDispatch.inspect(command);
        };
        port.execute=[this](const NativeCommandIdentity::Command &command) {
            return command.context.id.isEmpty()?dispatch.execute(command):contextDispatch.execute(command);
        };
        port.workspaceReady=[] {return resolveMainWindow()!=nullptr;};
        runtime=new SpeedEditorCommandRuntime(this->profiles,std::move(port),this);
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
    SpeedEditorMonitor::Port monitorPort() {
        const QPointer<SpeedEditorRuntime> guard(this);
        return {
            [guard] {
                SpeedEditorMonitor::Mapping result;if(!guard){result.reason="Speed Editor runtime is unavailable.";return result;}
                return SpeedEditorNativeMonitor::mapping(guard->profiles->committedProfile(),guard->runtime->commandLabels(),guard->contextDispatch.context());
            },
            [guard] {
                SpeedEditorMonitor::Input result;if(!guard){result.reason="Speed Editor runtime is unavailable.";return result;}
                return SpeedEditorNativeMonitor::input(guard->routing.activity());
            },
            [guard](bool observed){if(guard){if(observed)guard->routing.acquireObservation();else guard->routing.releaseObservation();}}
        };
    }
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
    SpeedEditorReportRouting routing;
    NativeCommandDispatch dispatch;
    MacNativeContextDispatch contextDispatch;
    std::shared_ptr<SpeedEditorProfiles> profiles;
    SpeedEditorCommandRuntime *runtime=nullptr;
    QTimer readiness;
};
}
