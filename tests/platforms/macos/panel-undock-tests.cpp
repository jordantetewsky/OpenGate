// SPDX-License-Identifier: MIT
#include "../../../src/core/panelundock.h"
#include <QPushButton>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir logs;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",logs.path().toUtf8());
    QWidget page;
    page.setAttribute(Qt::WA_DontShowOnScreen);
    QVBoxLayout layout(&page);
    QPushButton button;
    button.setObjectName("btnEditToggleEditIndexInDSM");
    button.setCheckable(true);
    layout.addWidget(&button);
    QWidget surface;
    surface.setObjectName("frameEditPageEditIndex");
    layout.addWidget(&surface);
    surface.hide();
    page.show();
    app.processEvents();

    ManagedPanelSession session;
    PanelUndock::Target panel{"Index",surface.objectName(),"EditIndex",false};
    panel.session=&session;
    InputCustomizationPanel input;
    ColorManagerPanel colors;
    bool managed=false;
    int completed=0;
    PanelUndock::Hooks hooks;
    hooks.owner=&page;
    hooks.target=[&](int) -> PanelUndock::Target & {return panel;};
    hooks.page=[&] {return &page;};
    hooks.movable=[&] {return managed;};
    hooks.stopping=[] {return false;};
    hooks.required=[](const QString &) {return false;};
    hooks.header=[] {return nullptr;};
    hooks.prepareSizing=[](QWidget *) {};
    hooks.update=[](int) {};
    hooks.failed=hooks.timedOut=[](int,const QString &) {assert(false);};
    hooks.ownerFor=[](QWidget *) {return nullptr;};
    hooks.restoringWorkspace=[] {return false;};
    hooks.reserve=[](QWidget *) {};
    hooks.dragging=[](const QString &) {return false;};
    hooks.complete=[&](int,QWidget *root,const QString &error) {
        assert(root==&page && error.isEmpty());
        ++completed;
    };
    PanelUndock undock(std::move(hooks),input,colors);
    undock.request(0,false);
    assert(!button.isChecked() && !panel.pending());
    managed=true;
    undock.request(0,false);
    assert(button.isChecked() && panel.pending());
    panel.cancel();
    surface.show();
    app.processEvents();
    assert(!panel.pending() && !session.active() && completed==0);

    surface.hide();
    undock.request(0,true);
    undock.request(0,true);
    assert(panel.pending());
    surface.show();
    app.processEvents();
    assert(!panel.pending() && session.active() && completed==1);
    assert(session.dock().isEmpty() && surface.parentWidget()==&page);
    panel.name="frameEditToolbarTop";
    panel.desired=true;
    undock.request(0,true);
    assert(!panel.desired && !session.active() && completed==1);
    std::puts("PASS: native guard, cancelled reveal, one restored undock and attached toolbar");
}
