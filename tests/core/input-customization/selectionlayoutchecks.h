// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorcustomization.h"
#include "../../../src/core/panelsession.h"
#include "assignmentrowfixture.h"
#include <QApplication>
#include <QScrollBar>

namespace OpenGateTest {
template<class Check> void speedEditorSelectionLayoutChecks(QTabWidget *tabs,Unbound::ManagedPanelSession &session,Check check) {
    auto page=tabs->widget(1);
    auto diagram=dynamic_cast<Unbound::SpeedEditorDiagram *>(page->findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto browser=page->findChild<QWidget *>("openGateDeviceCommandBrowser");
    auto behavior=page->findChild<QComboBox *>("openGateSpeedEditorBehaviorPreview");
    auto area=session.window()->findChild<QScrollArea *>();
    const auto settle=[] {for(int i=0;i<5;++i)QApplication::processEvents();};
    const auto click=[](QWidget *target,QPointF point) {
        QMouseEvent event(QEvent::MouseButtonPress,point,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(target,&event);
    };
    tabs->setCurrentIndex(1);settle();
    for(double scale:{1.,1.5}) {
        session.setInterfaceScale(scale);session.window()->resize(1300,950);settle();
        diagram->clearSelection();settle();
        area->verticalScrollBar()->setValue(qMin(30,area->verticalScrollBar()->maximum()));settle();
        const auto host=session.window()->geometry(),content=page->geometry(),device=diagram->geometry(),commands=browser->geometry();
        const auto minimum=page->minimumSizeHint();
        const int scroll=area->verticalScrollBar()->value(),range=area->verticalScrollBar()->maximum();
        const auto stable=[&]{settle();
            check(session.window()->geometry()==host && page->geometry()==content && page->minimumSizeHint()==minimum,
                "selecting a control preserves host/content size and minimum");
            check(diagram->geometry()==device && browser->geometry()==commands,
                "empty/action/mode/dial selections preserve diagram and command-browser geometry");
            check(area->verticalScrollBar()->value()==scroll && area->verticalScrollBar()->maximum()==range,
                "selection preserves outer overflow range and scroll position");
        };
        for(const auto &id:{"smart_insrt","in","jog","dial"}) {diagram->button(id)->click();stable();}
        diagram->button("smart_insrt")->click();stable();
        behavior->setCurrentIndex(1);stable();behavior->setCurrentIndex(2);stable();behavior->setCurrentIndex(0);stable();
        check(session.window()->isVisible() && diagram->selectedKey()=="smart_insrt",
            "changing button behavior keeps the editor and selected control open");
        selectAssignmentRow(page,"hold");stable();
        click(diagram,QPointF(diagram->width()/2.,diagram->height()/2.));stable();
        check(diagram->selectedKey()=="smart_insrt" && assignmentRows(page)->isVisible() &&
            assignmentRows(page)->selectedGesture()=="hold",
            "gray device surface keeps selected key, gesture and assignments visible");
        diagram->button("smart_insrt")->click();stable();
        check(diagram->selectedKey()=="smart_insrt" && assignmentRows(page)->isVisible(),
            "repeated key selection keeps the assignment area open");
        click(page,QPointF(1,1));settle();
        check(diagram->selectedKey()=="smart_insrt","page background is not the device deselection surface");
        click(page->findChild<QLabel *>("openGateSpeedEditorActiveKey"),QPointF(1,1));settle();
        check(diagram->selectedKey()=="smart_insrt","details background/text does not clear the selected key");
        diagram->clearSelection();stable();
    }
    session.setInterfaceScale(1.0);settle();
}
}
