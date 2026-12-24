// SPDX-License-Identifier: MIT
#pragma once
#include "modeindependentchecks.h"

namespace OpenGateTest {
template<class Check,class Settle>
void inputFloatingPresentationChecks(PanelControls &controls,Unbound::ManagedPanelSession *session,
                                     QTabWidget *content,QWidget *mainWindow,Check check,Settle settle,QJsonObject *expandedCheckpoint=nullptr) {
    if(!session || !content){check(false,"floating input fixture has its content");return;}
    const auto invoke=[&](const QString &id) {
        // Hidden fixtures do not receive Cocoa focus restoration after Close.
        QApplication::setActiveWindow(mainWindow);
        check(controls.invokeWorkflowCommand(id),"floating presentation command is accepted with main-window context");
    };
    auto host=session->window();const auto original=host->geometry();
    auto screen=host->screen();
    const auto margins=host->windowHandle()?host->windowHandle()->frameMargins():QMargins();
    const auto available=screen?screen->availableGeometry().marginsRemoved(margins):QRect();
    const auto desired=content->property("openGateFloatingMinimumSize").toSize();
    check(desired.isValid() && host->minimumSize()==desired.boundedTo(available.size()),
          "input floating host has a usable baseline minimum bounded by its screen");
    host->resize(100,80);settle(250);
    check(host->width()>=host->minimumWidth() && host->height()>=host->minimumHeight(),
          "input host cannot collapse below its usable minimum");
    // A screen smaller than the native baseline must remain usable through
    // overflow. Exercise that boundary without changing any real display mode.
    content->setProperty("openGateFloatingMinimumSize",available.size()*2);
    session->setFloatingGeometry(original);settle(250);
    check(host->minimumSize()==available.size(),"oversized native baseline is capped to usable screen size");
    content->setProperty("openGateFloatingMinimumSize",desired);
    session->setFloatingGeometry(original);settle(250);
    auto expand=controls.findChild<QPushButton *>("expand_"+Unbound::InputCustomizationPanel::id());
    check(expand,"input panel uses existing coordinator expansion entry");
    if(expand)expand->click();settle(450);
    check(host->property("unboundExpanded").toBool() && host->geometry()==available,
          "floating input expansion fills current usable screen instead of main workspace viewport");
    content->setCurrentIndex(1);settle(400);
    const auto expandedSaved=savedInputWorkspace()["panels"].toObject()[Unbound::InputCustomizationPanel::id()].toObject();
    check(Unbound::WorkspaceSettings::rectangle(expandedSaved)==original,
          "expanded input persistence retains original floating rectangle");
    check(expandedSaved["selected_tab"]==content->widget(1)->objectName(),
          "tab selection persists during expansion without replacing its original rectangle");
    check(expandedSaved["content_splitters"].toObject()["openGateSpeedEditorDivider"].toArray().size()==2,
          "diagram divider uses the existing on-disk workspace panel record");
    host->close();settle(400);
    const auto hiddenSaved=savedInputWorkspace()["panels"].toObject()[Unbound::InputCustomizationPanel::id()].toObject();
    check(session->hiddenByUser() && !host->isVisible() && !host->property("unboundExpanded").toBool() &&
          hiddenSaved["expanded"].toBool() && hiddenSaved["hidden"].toBool() &&
          Unbound::WorkspaceSettings::rectangle(hiddenSaved)==original,
          "expanded Close immediately hides and persists expansion while releasing temporary-expansion ownership");
    if(expandedCheckpoint)*expandedCheckpoint=savedInputWorkspace();
    invoke("panel.expand.frameConformTimelines");settle(350);
    check(session->hiddenByUser() && savedInputWorkspace()["panels"].toObject()[Unbound::InputCustomizationPanel::id()].toObject()["expanded"].toBool(),
          "expanding Timeline while editor is hidden preserves the editor's saved expansion preference");
    invoke("panel.expand.frameConformTimelines");settle(350);
    QToolButton *toggle=nullptr;
    for(auto widget:QApplication::allWidgets())if(widget->objectName()=="openGateToolbarDoor_"+Unbound::InputCustomizationPanel::id())
        toggle=qobject_cast<QToolButton *>(widget);
    const bool native=Unbound::PageWorkspaceState::mode(savedInputWorkspace())=="native";
    check(native ? !toggle : toggle && !toggle->isChecked(),
          "only the OpenGate layout includes the customization toolbar button");
    const auto recall=[&]{
        if (toggle) toggle->click();
        else invoke("panel.toggle."+Unbound::InputCustomizationPanel::id());
        settle(350);
    };
    recall();
    check(!session->hiddenByUser() && session->window()==host && host->geometry()==available &&
          content->currentIndex()==1 && (native || (toggle && toggle->isChecked())),
          "customization recall restores the expanded host and selected tab");
    recall();
    check(session->hiddenByUser(),"the same caller hides the expanded host");
    invoke("panel.toggle."+Unbound::InputCustomizationPanel::id());settle(350);
    check(!session->hiddenByUser() && host->geometry()==available && (native || (toggle && toggle->isChecked())),
          "the panel command recalls the same expansion");
    if(expand)expand->click();settle(400);
    check(!host->property("unboundExpanded").toBool() && host->geometry()==original,
          "second expansion command restores exact floating geometry");
    content->setCurrentIndex(1);settle(400);
    check(savedInputWorkspace()["panels"].toObject()[Unbound::InputCustomizationPanel::id()].toObject()["selected_tab"]==
              content->widget(1)->objectName(),"device tab selection uses existing session persistence");
}
}
