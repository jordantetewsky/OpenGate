// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorreportrouting.h"
#include "speededitornativegestures.h"
#include "nativecontextdispatch.h"
#include "nativepointercommand.h"
#include "../../core/speededitorcommandruntime.h"
#include "../../core/pagecontext.h"
#include "../../core/speededitorreadiness.h"
#include "../../core/speededitornativecommands.h"
#include "../../core/timelineshortcutcoordinates.h"
#include "speededitormonitoradapter.h"
#include "speededitornativeoperation.h"
#include "speededitororiginalsplit.h"
#include "speededitororiginaldirect.h"
#include "speededitororiginalsource.h"
#include "../../core/speededitorinputboundary.h"
#include "../../core/speededitorinputtranslation.h"

namespace Unbound {
// Supplies macOS native input/identity ports to the shared runtime coordinator.
// Owns adapter lifetime and retries discovery on workspace readiness events.
class SpeedEditorRuntime : public QObject {
public:
    explicit SpeedEditorRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,QObject *parent=nullptr)
        :QObject(parent),dispatch([] {return MacNativeImageVerification::supportedImage().valid;}),profiles(std::move(profiles)),
         readiness([this]{return runtime && runtime->needsRefresh();},[this]{runtime->refresh();},this) {
        SpeedEditorCommandRuntime::Port port;
        port.wholeReportRouting=true;
        port.nativeEscWheel=true;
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
                native.push_back({std::uint16_t(mapping.logicalKey),mapping.token,role,mapping.heldWheel,mapping.nativeEscWheel});
            }
            routing.publish(native,wheel);
        };
        port.takeReady=[this] {
            QList<SpeedEditorCommandRuntime::Request> requests;
            for(const auto &ready:routing.takeReady())requests.append(SpeedEditorInputTranslation::request(ready.input,ready.jogScale));
            return requests;
        };
        port.requestCurrent=[this](const SpeedEditorCommandRuntime::Request &request) {
            SpeedEditorReportRouting::Ready ready;
            ready.input=SpeedEditorInputTranslation::event(request);
            return routing.current(ready);
        };
        port.invalidateInput=[this]{routing.invalidateInput();};
        port.continuous.supports=MacSpeedEditorNativeOperation::supports;
        port.continuous.begin=[this](const QString &id){return operationResult(operation.begin(id));};
        port.continuous.update=[this](qint32 units,double scale){return operationResult(operation.update(units,scale));};
        port.continuous.finish=[this]{return operationResult(operation.finish());};
        port.continuous.current=[this](const auto &request){return routing.currentWheel(SpeedEditorInputTranslation::event(request));};
        port.originals=[](const QString &key,const QString &gesture,const SpeedEditorNativeSource *source) {
            if(source && !source->valid)return SpeedEditorOriginalCommands::Outcome{};
            if(source && !source->entered) {
                SpeedEditorOriginalCommands::Outcome suppressed;
                suppressed.kind=SpeedEditorOriginalCommands::Kind::NoAction;
                suppressed.policy=SpeedEditorGesturePolicy{false,1,false};return suppressed;
            }
            // Logical identities include nonphysical native families. Only the
            // exact known SPLIT identity can select that adapter here.
            const auto split=(!source || source->logicalKey==47)?
                MacSpeedEditorOriginalSplit::resolve(source?QString("split"):key,gesture):SpeedEditorOriginalCommands::Outcome{};
            return split.supported()?split:MacSpeedEditorOriginalDirect::resolve(key,gesture,
                MacSpeedEditorOriginalDirect::capability,[](const QString &){return false;},source);
        };
        port.sourcePrepare=[this](const SpeedEditorOriginalDelivery::SourceRequest &request,SpeedEditorOriginalDelivery::Completion complete) {
            return originalSource.prepare(request,std::move(complete));
        };
        port.release=[this] {
            // Retire source work while its actual registration can still run
            // the existing wheel owner's cleanup on the source runloop.
            originalSource.cancelPending();
            return routing.release();
        };
        port.inputFailure=[this] {return QString::fromLatin1(routing.failure());};
        port.inputStatus=[this] {
            const QByteArray status(routing.status());
            if(status=="waiting-for-native-speed-editor-registration")
                return QString("Connecting the Speed Editor to its saved mappings.");
            if(status=="waiting-for-neutral-speed-editor-input")
                return QString("Release the Speed Editor buttons to activate its saved mappings.");
            return QString();
        };
        port.capture=[](const QSet<QString> &ids) {
            auto ordinary=ids;
            for(const auto &id:ids)if(MacSpeedEditorNativeOperation::supports(id))ordinary.remove(id);
            auto result=NativeCommandDescriptors{}.capture(ordinary);
            for(const auto &id:ids)if(!ordinary.contains(id)) {
                result.commands.insert(id,{id,id,{}});
                result.labels.insert(id,SpeedEditorNativeCommands::label(id));
            }
            return result;
        };
        port.supports=[](const NativeCommandIdentity::Command &command) {
            if(MacSpeedEditorNativeOperation::supports(command.id))return true;
            if(MacNativePointerCommand::handles(command))return true;
            return command.context.id.isEmpty()?NativeCommandDispatch::supports(command):MacNativeContextDispatch::supports(command);
        };
        port.contexts=[this] {
            const auto native=contextDispatch.context();
            return SpeedEditorRuntimeCommands::Context{native.priority,native.fingerprint,native.reason};
        };
        port.inspect=[this](const NativeCommandIdentity::Command &command) {
            if(MacSpeedEditorNativeOperation::supports(command.id)) {
                NativeCommandDispatch::Result result;result.status=NativeCommandDispatch::Status::Supported;return result;
            }
            if(MacNativePointerCommand::handles(command))return pointerCommand.inspect(command);
            return command.context.id.isEmpty()?dispatch.inspect(command):contextDispatch.inspect(command);
        };
        port.execute=[this](const NativeCommandIdentity::Command &command) {
            if(MacSpeedEditorOriginalDirect::bodyForCommand(command)) {
                const auto native=originalDirect.execute(command);
                NativeCommandDispatch::Result result;result.reason=native.reason;
                result.status=native.ok?NativeCommandDispatch::Status::Invoked:NativeCommandDispatch::Status::Unavailable;
                return result;
            }
            if(command.id=="speed-editor.original.split.press") {
                const auto native=originalSplit.execute();
                NativeCommandDispatch::Result result;result.reason=native.reason;
                result.status=native.ok?NativeCommandDispatch::Status::Invoked:NativeCommandDispatch::Status::Unavailable;
                return result;
            }
            TimelineShortcutCoordinates::prepare();
            if(MacNativePointerCommand::handles(command))return pointerCommand.execute(command);
            return command.context.id.isEmpty()?dispatch.execute(command):contextDispatch.execute(command);
        };
        port.workspaceReady=[] {return resolveMainWindow()!=nullptr;};
        port.readinessChanged=[this]{readiness.request();};
        runtime=new SpeedEditorCommandRuntime(this->profiles,std::move(port),this);
        new SpeedEditorInputBoundary(this,[this]{if(runtime)runtime->invalidateInputContext();},
            [](QObject *object){return object && object->objectName().startsWith("WStackPage_");});
        readiness.request();
        if(qApp) {
            qApp->installEventFilter(this);
            connect(qApp,&QCoreApplication::aboutToQuit,this,[this] {readiness.stop();runtime->stop();});
        }
    }
    ~SpeedEditorRuntime() override {
        if(qApp)qApp->removeEventFilter(this);
        readiness.stop();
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
            readiness.request();
        }
        return false;
    }
private:
    static SpeedEditorContinuousRuntime::Result operationResult(const MacSpeedEditorNativeOperation::Result &result) {
        return {result.ok,result.active,result.reason};
    }
    SpeedEditorReportRouting routing;
    MacSpeedEditorNativeOperation::Session operation;
    MacSpeedEditorOriginalSplit::Command originalSplit;
    MacSpeedEditorOriginalDirect::Command originalDirect;
    SpeedEditorOriginalSource originalSource;
    NativeCommandDispatch dispatch;
    MacNativePointerCommand pointerCommand;
    MacNativeContextDispatch contextDispatch;
    std::shared_ptr<SpeedEditorProfiles> profiles;
    SpeedEditorCommandRuntime *runtime=nullptr;
    SpeedEditorReadiness readiness;
};
}
