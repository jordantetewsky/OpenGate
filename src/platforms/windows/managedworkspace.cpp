// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QPointer>
#include <atomic>
#include "clipcolorassignmentbackend.h"
#include "edittrackselection.h"
#include "editlanecolors.h"
#include "nativehistoryobserver.h"
#include "../../core/controller.h"
#include "../../core/panelcontrols.h"
#include "../../core/crashsession.h"
#include "../../core/interactiondiagnostics.h"
#include "../../core/surfacetrace.h"
#include "../../core/pagepanelinventory.h"
#include "../../core/workflowcommandbridge.h"
#include "../../core/workflowcommandresults.h"
#include "../../core/controllaunchrequests.h"
#include "../../core/bundledpresetseed.h"
// The tab adapter uses public Qt APIs. Keep one implementation while the
// installed macOS source tree stays fixed.
#include "../macos/timelinetabscrolling.h"
namespace {
// Windows bootstrap/lifetime only. The accepted shared PanelControls owns all
// layout, panel commands, native return and persistence; no second controller.
class ManagedWorkspaceService : public QObject {
public:
    explicit ManagedWorkspaceService(QObject *app):QObject(app) {
        setObjectName("openGateManagedWorkspaceService");
        journal=new Unbound::CrashSession(this);
        new Unbound::InteractionDiagnostics(this);
        new Unbound::SurfaceTrace(this);
        auto windows=new Unbound::WindowDiagnostics(this);qApp->installEventFilter(windows);
        new Unbound::PagePanelInventory(this);
        new Unbound::PagePanelInventory(this,Unbound::PagePanelInventory::Scope::MainWindow);
        Unbound::logEvent("helper.start",{{"backend","shared-managed-workspace"},{"platform","windows"},
            {"live_accepted",false},{"qt",qVersion()}});
        const auto directory=qEnvironmentVariable("UNBOUND_LAUNCH_DIRECTORY",Unbound::diagnosticDirectory());
        auto launches=new Unbound::ControlLaunchRequests(this,directory,[this] {
            if(!controls)return;
            controls->showNormal();Unbound::keepOnDisplay(controls);controls->raise();controls->activateWindow();
            Unbound::logEvent("controls.show");
        });
        const auto seedError=Unbound::seedBundledPresets(Unbound::settingsProfilePath("Arrangements.json"),":/OpenGate/BundledArrangements.json");
        if(!seedError.isEmpty())Unbound::logEvent("workspace.preset.seed.failed",{{"error",seedError}});
        // The palette editor and its profile storage are platform-independent.
        // Clip assignment and lane paint are enabled by their native adapters.
        if (!qEnvironmentVariableIsSet("OPENGATE_EXPERIMENTAL_COLOR_MANAGER"))
            qputenv("OPENGATE_EXPERIMENTAL_COLOR_MANAGER", "1");
        const bool nativeLaneColor = bool(Unbound::WindowsNativeImageIdentity::document());
        const bool nativeClipColor = Unbound::WindowsNativeEditTrackIdentity::supportedImageBase();
        if (nativeLaneColor && !qEnvironmentVariableIsSet("OPENGATE_EXPERIMENTAL_COLOR_PAINT"))
            qputenv("OPENGATE_EXPERIMENTAL_COLOR_PAINT", "1");
        if (nativeClipColor)
            Unbound::sessionClipColorAssignmentBackend() = new Unbound::WindowsClipColorAssignmentBackend(this);
        controls=new PanelControls;
        new Unbound::WindowsEditTrackSelectionDiscovery(this);
        if (nativeLaneColor) {
            new Unbound::WindowsNativeHistoryObserver(this);
            for (auto child : controls->children())
                if (auto commands = dynamic_cast<Unbound::ClipColorPreviewCommands *>(child)) {
                    new Unbound::WindowsEditLaneColors(this, *commands);
                    break;
                }
        }
        const auto tabScrolling=qEnvironmentVariable("OPENGATE_TIMELINE_TAB_SCROLLING");
        if(tabScrolling.isEmpty() || tabScrolling=="1" || tabScrolling=="smooth")
            new Unbound::TimelineTabScrolling(this);
        Unbound::logEvent("controls.ready",{{"visible",controls->isVisible()},{"startup","managed-workspace"}});
        new Unbound::WorkflowCommandBridge(this,directory,[this](QString id) {
            return controls&&controls->invokeWorkflowCommand(id);
        });
        new Unbound::WorkflowCommandResults(this,directory,[](const QJsonObject &result) {
            if(result["success"].toBool())Unbound::NativeCommandActivity::shared()->completed(result["command"].toString());
        });
        launches->consume(true);
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this] {
            delete controls.data();journal->markClean();Unbound::flushDiagnostics();
        });
    }
    ~ManagedWorkspaceService() override {delete controls.data();}
private:
    QPointer<PanelControls> controls;Unbound::CrashSession *journal=nullptr;
};
std::atomic<bool> started{false};
}
// Preserve the existing idempotent GUI-thread handoff used by the launcher.
bool Unbound::startController() {
    auto app=qobject_cast<QApplication *>(QCoreApplication::instance());
    if(!app||QCoreApplication::closingDown())return false;
    if(started.exchange(true))return true;
    if(!QMetaObject::invokeMethod(app,[app]{new ManagedWorkspaceService(app);},Qt::QueuedConnection)) {
        started=false;return false;
    }
    return true;
}
