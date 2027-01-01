// SPDX-License-Identifier: MIT
#pragma once
#include <QFileSystemWatcher>
#include <QSaveFile>
#include "panelcontrols.h"
#if defined(__arm64__)
#include "nativecolorprofilediagnostics.h"
#endif
#include "crashsession.h"
#include "interactiondiagnostics.h"
#include "activationbridge.h"
#include "responsiveness.h"
#include "surfacetrace.h"
#include "clipcolorprobe.h"
#include "keyboardprobe.h"
#include "speededitorinputprobe.h"
#include "speededitorruntime.h"
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
#include "trackpadruntime.h"
#include "speededitorkeyboarddelivery.h"
#include "keyboardgestureinput.h"
#include "nativemarkerpaint.h"
#include <QToolTip>
#include "../../core/keyboardlayerattachment.h"
#endif
#include "boundarydiagnostics.h"
#include "pagepanelinventory.h"
#include "workflowcommandbridge.h"
#include "workflowcommandresults.h"
#include "timelinetabscrolling.h"
#include "../../core/controllaunchrequests.h"
#if defined(OPENGATE_NATIVE_COLOR_PROBE_HEADER) && defined(__arm64__)
#include OPENGATE_NATIVE_COLOR_PROBE_HEADER
#elif defined(__arm64__)
#include "nativeeditlanecolors.h"
#endif

namespace Unbound {
class ControlService : public QObject
{
public:
    explicit ControlService(QObject *parent) : QObject(parent)
    {
        setObjectName(QStringLiteral("unboundControlService"));
        // Initialize the shared color commands before constructing PanelControls.
        // The native lane and clip adapters validate the running Resolve image.
        for (const char *setting : {"OPENGATE_EXPERIMENTAL_COLOR_MANAGER",
                                    "OPENGATE_EXPERIMENTAL_COLOR_PAINT",
                                    "OPENGATE_PERSISTENT_CLIP_COLORS"})
            if (!qEnvironmentVariableIsSet(setting)) qputenv(setting, "1");
        journal=new CrashSession(this);
        new InteractionDiagnostics(this);
        new ResolveActivationBridge(this);
        new ResponsivenessProbe(this);
        new SurfaceTrace(this);
        new ClipColorProbe(this);
        new KeyboardProbe(this);
        const auto tabScrolling=qEnvironmentVariable("OPENGATE_TIMELINE_TAB_SCROLLING");
        if(tabScrolling.isEmpty() || tabScrolling=="1" || tabScrolling=="smooth")new TimelineTabScrolling(this);
        new BoundaryDiagnostics(this);
        new PagePanelInventory(this);
        directory = qEnvironmentVariable("UNBOUND_LAUNCH_DIRECTORY",
            QDir::homePath() + QStringLiteral("/Library/Logs/OpenGate"));
        new SpeedEditorInputProbe(this,directory);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
        trackpadPreferences=std::make_shared<TrackpadPreferences>();
#endif
        speedEditorRuntime=new SpeedEditorRuntime(deviceProfiles,this,trackpadPreferences);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
        heldAdapter=new KeyboardHeldEditAdapter([this]{return speedEditorRuntime?speedEditorRuntime->prepareKeyboardJog():QString("Speed Editor runtime unavailable.");},this);
        heldAdapter->zoom=[runtime=speedEditorRuntime](int steps,bool finish) {
            return runtime?runtime->keyboardZoom(steps,finish):QString("Timeline zoom is unavailable.");
        };
        auto *trackpad=new TrackpadRuntime(trackpadPreferences,this);
        trackpadRuntime=trackpad;
        trackpad->openClipColorSelector=[this]{return controls && controls->invokeWorkflowCommand("clip-color.selector");};
        ClipColorSelector::setInputPort({
            [runtime=trackpadRuntime]{if(runtime) runtime->beginSelector();},
            [runtime=trackpadRuntime](bool resume){if(runtime) runtime->endSelector(resume);},
            [runtime=trackpadRuntime](const QWheelEvent &event){return runtime && runtime->selectorOwnsWheel(event);},
            [runtime=trackpadRuntime](QObject *receiver){return runtime && runtime->isStopControl(receiver);}
        });
        using JogOwner=KeyboardHeldJogCapture::Owner;
        ClipColorSelector::setPhysicalJogPort({
            [runtime=speedEditorRuntime,adapter=heldAdapter]{
                return runtime && adapter && !adapter->active() &&
                    runtime->prepareKeyboardJog().isEmpty() && KeyboardHeldJogCapture::begin(JogOwner::ColorSelector);
            },
            []{return KeyboardHeldJogCapture::take(JogOwner::ColorSelector);},
            []{KeyboardHeldJogCapture::end(JogOwner::ColorSelector);}
        });
        trackpad->heldEditActive=[adapter=heldAdapter]{return adapter && adapter->active();};
        trackpad->heldEditSpeed=[adapter=heldAdapter]{return adapter?adapter->gestureSpeedAction():GestureSpeed::Action::None;};
        trackpad->heldEditMotion=[adapter=heldAdapter](int delta){return adapter && adapter->move(delta);};
        trackpad->finishHeldEdit=[adapter=heldAdapter]{if(adapter)adapter->finish();};
        trackpad->isExtendEditShortcut=[this](const QKeySequence &key){
            return controls && controls->nativeShortcutOwners(key).contains("editNudgeTrimStepExtendEdit");
        };
#endif
        launches=new ControlLaunchRequests(this,directory,[this]{showControls();});
        #ifdef UNBOUND_FEATURE_MANIFEST
        logEvent("helper.feature-manifest", {{"manifest", QJsonDocument::fromJson(QByteArray(UNBOUND_FEATURE_MANIFEST)).object()}});
#endif
        logEvent(QStringLiteral("helper.start"), {{"executable", QCoreApplication::applicationFilePath()}});
#if defined(__arm64__)
        logEvent("color.profile", MacNativeColorDiagnostics::profile());
#endif
        // Initialize menus, native decorations and saved workspace restoration
        // without putting a second UI in front of Resolve on every launch.
        controls = new PanelControls(NativeKeyboardEditor::create,deviceProfiles,speedEditorStatus(),trackpadPreferences);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
        keyboardDoubles=std::make_unique<KeyboardDoubleTapProfiles>();keyboardHolds=std::make_unique<KeyboardHeldEditProfiles>();keyboardChords=std::make_unique<KeyboardChordProfiles>();
        keyboardInput=new KeyboardGestureInput([this]{return controls?controls->activeKeyboardPreset():QString();},*keyboardDoubles,*keyboardHolds,*heldAdapter,this,[](const QSet<QString> &ids){return NativeCommandDescriptors{}.capture(ids).commands;},[]{return qApp->applicationState()==Qt::ApplicationActive;},keyboardChords.get());
        keyboardInput->nativeEditClipToggleShortcut=[this]{return controls?controls->nativeEditClipToggleShortcut():QKeySequence{};};
        keyboardInput->gestureSpeedAction=[this]{
            const auto action=trackpadRuntime?trackpadRuntime->gestureSpeedAction():GestureSpeed::Action::None;
            if(action!=GestureSpeed::Action::None || !speedEditorRuntime)return action;
            return speedEditorRuntime->wheelActive()?GestureSpeed::Action::Jog:GestureSpeed::Action::None;
        };
        keyboardInput->cycleWheel=[this]{
            const auto action=trackpadRuntime?trackpadRuntime->gestureSpeedAction():GestureSpeed::Action::None;
            if(action!=GestureSpeed::Action::None)GestureSpeed::session().cycle(action);
            else if(speedEditorRuntime)speedEditorRuntime->wheelPrecision().cycle();
        };
        keyboardInput->trackpadEditing=[this]{return trackpadRuntime && trackpadRuntime->editingGestureActive();};
        keyboardInput->nativeHeldBindings=[this]{return controls?controls->nativeHeldKeyboardBindings():QJsonObject{};};
        keyboardInput->nativeSpeedEditorActions=[this]{return controls?controls->nativeSpeedEditorKeyboardActions():QJsonObject{};};
        keyboardInput->markers.picker=[this]{return controls?controls->colorSelector():nullptr;};
        speedEditorRuntime->openColor=[this](const QString &id) -> SpeedEditorCommandRuntime::ColorWheel {
            const bool opened=ClipColorSelector::invokeDeviceWheel([this,&id]{
                if(MarkerColorCommands::isSelector(id))return keyboardInput && keyboardInput->markers.openSelector();
                return SpeedEditorDialCommands::clipColor(id) && controls && speedEditorRuntime &&
                    controls->openDeviceColorSelector(speedEditorRuntime->activeTimeline());
            });
            if(!opened)return {};
            const auto input=ClipColorSelector::active()->deviceInput();
            if(!input)return {};
            return {[input](int steps){return input(steps,false);},[input](bool commit){return input(0,commit);}};
        };
        keyboardInput->markers.playing=TrackpadPlaybackSession::playing;
        auto *markerPaint=new NativeMarkerPaint(this);
        MacSpeedEditorNativeOperation::editCapture()=[paint=QPointer<NativeMarkerPaint>(markerPaint)]
            (auto operation,const auto &state) -> MacSpeedEditorNativeOperation::EditCompletion {
            if(!paint)return {};
            return paint->heldEdit(operation==MacSpeedEditorNativeOperation::Operation::Move,
                                   state.transaction,state.compound);
        };
        markerPaint->palette=[this]() -> ColorPalette * {
            auto *picker=controls?controls->colorSelector():nullptr;
            return picker?&picker->colorPalette():nullptr;
        };
        keyboardInput->markers.playhead=[markerPaint](QWidget *surface){return markerPaint->playheadX(surface);};
        keyboardInput->markers.currentPaint=[markerPaint](QWidget *surface){return markerPaint->currentPaint(surface);};
        keyboardInput->markers.preview=[markerPaint](const auto &target,const auto *paint) {
            markerPaint->preview(target,paint);
        };
        keyboardInput->markers.commit=[markerPaint](const auto &target,const auto &swatch) {
            return markerPaint->commit(target,swatch);
        };
        keyboardInput->markers.shortcut=[this](const QKeySequence &key,const QString &page){
            return controls?controls->markerShortcut(key,page):QString();
        };
        keyboardInput->invokeNativeSpeedEditorAction=[this](QString id){return invokeSpeedEditorKeyboardAction(id);};
        keyboardInput->invokeClipColorSelector=[this](int key){return ClipColorSelector::invokeHeld(key,[this]{return controls && controls->invokeWorkflowCommand("clip-color.selector");});};
        connectKeyboardLayers();
#endif
        logEvent("controls.ready",{{"visible",controls->isVisible()},{"startup","native-workspace"}});
        new WorkflowCommandBridge(this,directory,[this](QString id) {
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
            if(id.startsWith("keyboard.speed-editor."))return invokeSpeedEditorKeyboardAction(id.mid(QStringLiteral("keyboard.speed-editor.").size()));
            if(id.startsWith("keyboard.held.")) {
                // Workflow menu invocation has no key-up event. The actual
                // native shortcut is intercepted by KeyboardGestureInput.
                QToolTip::showText(QCursor::pos(),QStringLiteral("Assign this command in Keyboard Customization, then hold its key while jogging on the Edit timeline."));
                return true;
            }
#endif
            return controls && controls->invokeWorkflowCommand(id);
        });
        new WorkflowCommandResults(this,directory,[](const QJsonObject &result) {
            if(result["success"].toBool())NativeCommandActivity::shared()->completed(result["command"].toString());
        });
#if defined(OPENGATE_NATIVE_COLOR_PROBE_HEADER) && defined(__arm64__)
        installNativeColorProbeService(this,directory);
#elif defined(__arm64__)
        new NativeEditLaneColors(this);
#endif
        launches->consume(true);
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this] { journal->markClean(); });
    }
    ~ControlService() override {
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
        if(auto *selector=ClipColorSelector::active())selector->cancel();
        ClipColorSelector::setPhysicalJogPort({});
        ClipColorSelector::setInputPort({});
        delete keyboardInput.data();
#endif
        delete controls.data();
    }
    void showControls()
    {
        if (!controls) {
            controls = new PanelControls(NativeKeyboardEditor::create,deviceProfiles,speedEditorStatus(),trackpadPreferences);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
            connectKeyboardLayers();
#endif
        }
        controls->showNormal();
        keepOnDisplay(controls);
        controls->raise();
        controls->activateWindow();
        logEvent(QStringLiteral("controls.show"));
    }
private:
    CrashSession *journal=nullptr;
    ControlLaunchRequests *launches=nullptr;
    std::shared_ptr<SpeedEditorProfiles> deviceProfiles=std::make_shared<SpeedEditorProfiles>();
    QPointer<SpeedEditorRuntime> speedEditorRuntime;
    std::shared_ptr<TrackpadPreferences> trackpadPreferences;
    QPointer<PanelControls> controls;
    QString directory;
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(__arm64__)
    QPointer<KeyboardHeldEditAdapter> heldAdapter;
    QPointer<KeyboardGestureInput> keyboardInput;
    QPointer<TrackpadRuntime> trackpadRuntime;
    bool invokeSpeedEditorKeyboardAction(const QString &id) {
        if(id=="jog" || id=="shuttle" || id=="scroll") {
            const bool success=trackpadRuntime && trackpadRuntime->selectKeyboardMode(id);
            logEvent("keyboard.speed-editor.mode",{{"mode",id},{"success",success}});return success;
        }
        const auto error=MacSpeedEditorKeyboardDelivery::invoke(id);
        logEvent("keyboard.speed-editor.command",{{"command",id},{"success",error.isEmpty()},{"reason",error}});return error.isEmpty();
    }
    std::unique_ptr<KeyboardDoubleTapProfiles> keyboardDoubles;
    std::unique_ptr<KeyboardHeldEditProfiles> keyboardHolds;
    std::unique_ptr<KeyboardChordProfiles> keyboardChords;
    void connectKeyboardLayers() {
        controls->registerMarkerSelector([input=keyboardInput]{return input && input->markers.available();},
                                         [input=keyboardInput]{if(input)input->markers.openSelector();});
        const auto state=std::make_shared<KeyboardLayerEditingState>(*keyboardDoubles,*keyboardHolds,keyboardChords.get());
        controls->setKeyboardLayer([this,state](QDialog *editor) {
            KeyboardLayerAttachment::install(editor,*keyboardDoubles,*keyboardHolds,[this]{return controls?controls->activeKeyboardPreset():QString();},
                [input=keyboardInput]{if(input)input->refresh();},NativeCommandIdentity::snapshot,state);
        },[input=keyboardInput]{if(input)input->refresh(false);});
    }
#endif
    SpeedEditorCustomization::RuntimeStatus speedEditorStatus() const {
        return [runtime=speedEditorRuntime](const QString &key) {
            return runtime?runtime->describe(key):QString("Hardware remapping is not active.");
        };
    }
};
}
