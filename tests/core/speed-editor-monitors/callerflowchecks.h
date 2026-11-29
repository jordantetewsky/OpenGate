// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/panelcontrols.h"

namespace OpenGateTest {
// Supplies copied runtime observations to the real Panels/menu/session/widget
// chain. The native workspace tree is reused from panel-caller-flow-tests.
struct MonitorCallerScenario {
    Unbound::SpeedEditorMonitor::Mapping mapping;
    Unbound::SpeedEditorMonitor::Input input;
    int mappingReads=0,inputReads=0,leases=0,starts=0,stops=0;
    QStringList setupErrors;
    explicit MonitorCallerScenario(const QString &path) {
        Unbound::SpeedEditorProfiles profiles(path);
        const auto record=[&](const QString &error){if(!error.isEmpty())setupErrors.append(error);};
        record(profiles.create("Monitor fixture"));
        record(profiles.assign("cam_9","press",{{"command","zoomOut"}}));
        record(profiles.assign("cam_9","press",{{"command","timelineZoom"}},{},"EditTimeline"));
        record(profiles.assign("cam_9","press",{{"command","nodeZoom"}},{},"ColorNodegraph"));
        record(profiles.setBehavior("cut","modifier"));
        record(profiles.setBehavior("ripl_owr","mode"));
        record(profiles.assign("ripl_owr","left",{{"command","zoomOut"}}));
        record(profiles.assign("ripl_owr","right",{{"command","zoomIn"}}));
        record(profiles.assign("cam_9","press",{{"command","nextMarker"}},"cut","EditTimeline"));
        record(profiles.save());mapping.profile=profiles.current();
        mapping.labels={{"zoomOut","Zoom Out"},{"zoomIn","Zoom In"},{"timelineZoom","Timeline Zoom"},{"nodeZoom","Node Zoom"},{"nextMarker","Next Marker"}};
        mapping.context={"EditTimeline","Edit Timeline"};mapping.priority=QStringList{"EditTimeline"};
        input.observationEpoch=1;input.connected=true;input.known=true;
    }
    Unbound::SpeedEditorMonitor::Port port() {
        return {[this]{++mappingReads;return mapping;},[this]{++inputReads;return input;},
            [this](bool enabled){leases+=enabled?1:-1;if(enabled)++starts;else ++stops;}};
    }
};
inline Unbound::ManagedPanelSession *monitorSession(PanelControls &controls,int index) {
    for(auto object:controls.children())if(auto session=dynamic_cast<Unbound::ManagedPanelSession *>(object))
        if(session->window() && session->window()->objectName()=="unboundFloating_"+Unbound::SpeedEditorMonitorPanels::id(index))return session;
    return nullptr;
}
template<class Check,class Settle>
void monitorCallerChecks(PanelControls &controls,Unbound::PanelCallerMenu *callers,QWidget *main,
                         MonitorCallerScenario &scenario,Check check,Settle settle) {
    using namespace Unbound;
    check(scenario.setupErrors.isEmpty(),"monitor fixture saves every chosen mapping without schema or control-ID errors");
    if(!scenario.setupErrors.isEmpty())return;
    auto trigger=[&](int index) {
        QMenu menu;callers->populateFlat(&menu);int found=0;
        for(auto action:menu.actions())if(action->text()==SpeedEditorMonitorPanels::label(index)) {
            ++found;check(!action->menu(),"monitor entry is directly actionable in flat Panels inventory");action->trigger();
        }
        check(found==1,"each monitor has exactly one flat Panels entry");settle(300);
    };
    check(scenario.inputReads==0 && scenario.mappingReads==0 && scenario.starts==0 && scenario.leases==0,
        "startup and idle Panels registration perform no monitor reads or observer work");
    check(!main->findChild<QWidget *>(SpeedEditorMonitorPanels::id(0)) &&
        !main->findChild<QWidget *>(SpeedEditorMonitorPanels::id(1)),"monitor content is not constructed before first opening");
    auto editPage=main->findChild<QWidget *>("WStackPage_Conform");
    auto colorPage=main->findChild<QWidget *>("WStackPage_Color");
    auto pages=editPage?qobject_cast<QStackedWidget *>(editPage->parentWidget()):nullptr;
    struct RestorePage {
        QPointer<QStackedWidget> pages;QPointer<QWidget> original;
        ~RestorePage(){if(pages && original)pages->setCurrentWidget(original);}
    } restore{pages,pages?pages->currentWidget():nullptr};
    check(pages && colorPage,"monitor page-switch fixture has actual native Edit and Color surfaces");
    if(pages && colorPage)pages->setCurrentWidget(colorPage);
    scenario.mapping.context={"ColorNodegraph","Color Nodes"};scenario.mapping.priority=QStringList{"ColorNodegraph"};settle(350);
    const auto mainFrame=main->geometry();trigger(0);auto shortcuts=monitorSession(controls,0);
    check(shortcuts && shortcuts->active() && !shortcuts->hiddenByUser(),"flat Panels shortcut entry creates and shows actual independent panel session");
    if(!shortcuts)return;
    auto host=shortcuts->window();auto table=host->findChild<QTreeWidget *>("openGateSpeedEditorShortcutMonitorRows");
    const auto has=[&](const QString &label){
        if(!table)return false;
        for(int i=0;i<table->topLevelItemCount();++i) {
            for(int j=0;j<table->columnCount();++j)if(table->topLevelItem(i)->text(j)==label)return true;
        }
        return false;
    };
    const auto textContains=[](QWidget *surface,const QString &text){for(auto label:surface->findChildren<QLabel *>())if(label->text().contains(text))return true;return false;};
    check(table && has("Node Zoom") && textContains(host,"Color Nodes"),"first opening on Color renders committed native-context mapping without requiring Edit page");
    auto shortcutContent=dynamic_cast<SpeedEditorMonitorWidget *>(host->findChild<QWidget *>(SpeedEditorMonitorPanels::id(0)));
    const auto beforeRefresh=scenario.mappingReads;
    if(shortcutContent){shortcutContent->refresh();shortcutContent->refresh();}
    check(scenario.mappingReads==beforeRefresh+2,"shortcut refresh does not double-throttle an already paced timer tick");
    check(scenario.leases==1 && scenario.inputReads>0 && scenario.mappingReads>0,"visible monitor acquires exactly one observation lease and reads real projection inputs");
    check(!main->findChild<QWidget *>(InputCustomizationPanel::id()) && !monitorSession(controls,1),
        "opening shortcuts constructs neither keyboard editor nor activity monitor");
    trigger(1);auto activity=monitorSession(controls,1);
    check(activity && activity->active() && activity->window()!=host && scenario.leases==2,
        "input monitor has a separate window and independent visibility lease");
    if(!activity)return;
    auto inputHost=activity->window();auto diagram=dynamic_cast<SpeedEditorDiagram *>(inputHost->findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto content=dynamic_cast<SpeedEditorMonitorWidget *>(inputHost->findChild<QWidget *>(SpeedEditorMonitorPanels::id(1)));
    check(diagram && content && main->geometry()==mainFrame,"activity panel contains actual physical diagram and leaves main workspace geometry alone");
    if(!diagram || !content)return;
    check(diagram->button("ripl_owr")->hasModeIndicator() && !diagram->button("ripl_owr")->isModeActive(),
        "saved mode assignment is a neutral marker until routing supplies verified live state");
    scenario.input.presses["ripl_owr"]=1;content->refresh();
    check(!diagram->button("ripl_owr")->isModeActive(),"physical mode-key pulse alone cannot imply mode activation");
    scenario.input.activeCustomModes=QStringList{"ripl_owr"};content->refresh();
    check(diagram->button("ripl_owr")->isModeActive(),"live confirmed custom mode lights independently of key hold");
    scenario.input.activeCustomModes.clear();content->refresh();
    check(!diagram->button("ripl_owr")->isModeActive(),"native exit or held-operation suspension clears the live custom mode light");
    scenario.input.activeCustomModes=QStringList{"ripl_owr"};scenario.input.connected=false;content->refresh();
    check(!diagram->button("ripl_owr")->isModeActive(),"disconnection clears mode illumination even with a stale source snapshot");
    scenario.input.activeCustomModes.clear();scenario.input.connected=true;
    if(pages && editPage)pages->setCurrentWidget(editPage);
    scenario.mapping.context={"EditTimeline","Edit Timeline"};scenario.mapping.priority=QStringList{"EditTimeline"};settle(350);
    scenario.input.held=QStringList{"cut"};settle(300);
    check(has("Next Marker") && diagram->button("cam_9")->assignmentLabel()=="Next Marker",
        "held modifier resolves alternate command in both independent monitor surfaces");
    check(textContains(host,"CUT") && textContains(inputHost,"CUT"),"both monitor headings explicitly identify the active CUT modifier");
    scenario.input.presses["cam_9"]=1;content->refresh();
    check(diagram->button("cam_9")->isDown(),"brief physical press counter produces visible pulse even after key release");
    settle(210);check(!diagram->button("cam_9")->isDown() && diagram->button("cut")->isDown(),
        "released button pulse expires while physically held modifier remains illuminated");
    scenario.input.wheelSequence=1;scenario.input.wheelDirection=-1;content->refresh();
    check(diagram->button("dial")->isChecked() && textContains(inputHost,"Dial left"),"wheel activity indicates physical direction and animates dial");
    scenario.input.held.clear();scenario.mapping.context={"ColorNodegraph","Color Nodes"};scenario.mapping.priority=QStringList{"ColorNodegraph"};
    const auto contextUpdated=[&]{return has("Node Zoom") && !has("Next Marker") &&
        diagram->button("cam_9")->assignmentLabel()=="Node Zoom" && textContains(host,"Color Nodes");};
    QElapsedTimer contextWait;contextWait.start();
    while(!contextUpdated() && contextWait.elapsed()<1000)settle(20);
    check(contextUpdated(),
        "native context transition and modifier release update table and diagram together");
    if(pages && colorPage) {
        pages->setCurrentWidget(colorPage);settle(350);
        check(host->isVisible() && inputHost->isVisible() && scenario.leases==2,
            "both independent monitors remain visible and observing on native Color page");
        QMenu colorMenu;callers->populateFlat(&colorMenu);int available=0;
        for(auto action:colorMenu.actions())for(int i=0;i<2;++i)
            if(action->text()==SpeedEditorMonitorPanels::label(i) && action->isEnabled())++available;
        check(available==2,"flat Color-page Panels inventory exposes both monitor entry points");
        trigger(0);check(shortcuts->hiddenByUser(),"Color-page monitor entry hides the retained shortcut window");
        trigger(0);check(shortcuts->window()==host && host->isVisible() && !shortcuts->hiddenByUser(),
            "Color-page monitor entry recalls the same surface without switching to Edit");
        check(pages->currentWidget()==colorPage,"monitor hide and recall never mutate the native page selection");
        pages->setCurrentWidget(editPage);settle(350);
    }
    QMenu menu;callers->populateFlat(&menu);
    for(auto action:menu.actions())if(action->text()==InputCustomizationPanel::label()){action->trigger();break;}
    settle(300);auto keyboard=inputSession(controls);
    check(keyboard && keyboard->window()!=host && keyboard->window()!=inputHost,
        "keyboard customization is a third independent surface rather than a monitor tab");
    if(keyboard)keyboard->setHiddenByUser(true);
    host->setGeometry(170,150,1000,560);settle(150);const auto geometry=host->geometry();
    host->close();settle(200);
    check(shortcuts->hiddenByUser() && scenario.leases==1 && !activity->hiddenByUser(),
        "window close hides only shortcuts and releases only its observer lease");
    inputHost->showMinimized();settle(150);
    const auto minimizedInputs=scenario.inputReads,minimizedMappings=scenario.mappingReads;settle(350);
    check(inputHost->isMinimized() && scenario.leases==0 && scenario.inputReads==minimizedInputs && scenario.mappingReads==minimizedMappings,
        "minimized input monitor releases observation and performs no hidden rendering reads");
    inputHost->showNormal();settle(150);
    check(activity->window()==inputHost && !inputHost->isMinimized() && scenario.leases==1,
        "unminimizing resumes the existing activity surface and one observation lease");
    inputHost->close();settle(100);const auto inputReads=scenario.inputReads,mappingReads=scenario.mappingReads;settle(350);
    check(activity->hiddenByUser() && scenario.leases==0 && scenario.inputReads==inputReads && scenario.mappingReads==mappingReads,
        "hiding both monitors stops all observer reads and periodic rendering work");
    trigger(0);
    check(shortcuts->window()==host && host->geometry()==geometry && !shortcuts->hiddenByUser() && scenario.leases==1,
        "Panels recall reuses same shortcut surface and retained geometry");
    trigger(0);trigger(1);
    check(activity->window()==inputHost && !activity->hiddenByUser() && scenario.leases==1,
        "input monitor recalls independently without replacing its retained surface");
    trigger(1);check(scenario.leases==0 && scenario.starts==scenario.stops,"all monitor leases balance after assembled hide and recall flow");
}
}
