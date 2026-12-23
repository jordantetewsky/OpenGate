// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include <QThread>
#include <QVBoxLayout>
#include "../../../src/core/panelexpansioncontroller.h"

namespace OpenGateTest {
template<class Check>
void expansionMotionChecks(Check check) {
    const auto prior=qgetenv("UNBOUND_TEST_HIDDEN_HOSTS");
    qputenv("UNBOUND_TEST_HIDDEN_HOSTS","1");
    const auto pump=[](int ms) {
        QElapsedTimer elapsed;elapsed.start();
        while(elapsed.elapsed()<ms){QApplication::processEvents();QThread::msleep(1);}
    };
    for(const auto &panelName:{QString("widgetEditSourcePlayer"),QString("frameEditPageMediaPool"),QString("frameConformTimelines")})
    for(bool grouped:{false,true}) {
        QWidget main;main.setAttribute(Qt::WA_DontShowOnScreen);main.resize(1000,700);
        auto layout=new QVBoxLayout(&main);
        auto source=new QWidget(&main);source->setObjectName(panelName);
        auto nativeContent=new QVBoxLayout(source);nativeContent->addWidget(new QLabel("Native content",source));
        layout->addWidget(source);main.show();pump(20);
        Unbound::ManagedPanelSession session;
        check(session.undock(source,&main,"Source").isEmpty(),"motion fixture acquires real session ownership");
        QWidget group(&main,Qt::Tool);group.setAttribute(Qt::WA_DontShowOnScreen);group.resize(500,350);
        auto groupLayout=new QVBoxLayout(&group);
        auto nestedTabs=new QTabWidget(&group);groupLayout->addWidget(nestedTabs);
        auto nestedSplit=new QSplitter(Qt::Vertical);nestedTabs->addTab(nestedSplit,"Panels");nestedTabs->addTab(new QLabel("Other tab"),"Other");
        auto cell=new QWidget;cell->setObjectName("unboundGroupCell_motionFixture");nestedSplit->addWidget(cell);nestedSplit->addWidget(new QLabel("Sibling"));
        Unbound::setNativeGroupSurfaceClipping(cell);
        if(grouped) {
            const auto error=session.attachToGroup(cell);
            check(error.isEmpty(),"motion fixture uses the grouped expansion path");
            if(!error.isEmpty()){session.dock();continue;}
            group.show();session.finishGroupTransfer();
        } else session.window()->setGeometry(100,100,450,300);
        pump(25);
        int notifications=0;session.changed=[&]{++notifications;};
        Unbound::PanelExpansionController expansion(nullptr);
        expansion.running=[] {return true;};expansion.update=[](int) {};expansion.save=[] {};
        expansion.report=[&](QString){check(false,"motion expansion reports no error");};
        const QRect destination(30,40,900,600);
        expansion.contentBounds=[&](QWidget *) {return destination;};
        bool prepared=false;
        expansion.presentationChanged=[&] {
            if(expansion.index()<0)return;
            auto host=grouped?session.expandedWindow():session.window();
            const auto before=host->geometry();
            QThread::msleep(90); // Reproduce the installed post-start callback stall.
            expansion.refreshGeometry();
            check(host->geometry()==before,"preparation callbacks cannot snap an expansion to its final bounds");
            prepared=true;
        };
        Unbound::PanelExpansionController::Target target;
        target.index=0;target.name=source->objectName();target.session=&session;target.workspace=&main;
        const auto original=session.window()->geometry();
        target.saved={{"x",original.x()},{"y",original.y()},{"width",original.width()},{"height",original.height()},{"hidden",false}};
        target.pending=[] {return false;};target.undock=[] {};target.cancelPending=[] {};
        target.restored=[] {};target.restoreSaved=[](QJsonObject) {};target.restoreNative=[](QJsonObject){return QString();};
        expansion.begin(target,&main);
        auto host=grouped?session.expandedWindow():session.window();
        const auto start=host->geometry();
        const auto margins=host->isWindow() && host->windowHandle()?host->windowHandle()->frameMargins():QMargins();
        auto expected=destination.adjusted(margins.left(),margins.top(),-margins.right(),-margins.bottom());
        if(!host->isWindow())expected.moveTopLeft(host->parentWidget()->mapFromGlobal(expected.topLeft()));
        check(!grouped || (!host->isWindow() && source->window()==&group),"grouped expansion remains a child of the same OS window");
        const bool direct=grouped && panelName=="frameConformTimelines";
        check(prepared && notifications==0 && (direct?start==expected:start!=expected),"visible expansion prepares its geometry without broadcasting a visibility change");
        pump(40);
        if(direct)check(host->geometry()==expected,"grouped Timeline is committed to final geometry at first presentation");
        else check(host->geometry()!=start && host->geometry()!=expected,"other panels retain intermediate frames after slow preparation");
        pump(160);check(host->geometry()==expected,"expansion reaches settled viewport bounds");
        check(source->isVisible() && host->isAncestorOf(source),"nested Media Pool and Source content remain visible inside the expanded surface");
        if(direct) {expansion.toggleReturn();check(expansion.index()==-1,"grouped Timeline returns in one transaction");}
        else expansion.restore();
        pump(20);
        check(notifications==0 && (!grouped || source->window()==&group),"restore retains visibility and returns grouped content without redundant door notifications");
        // A real hidden-state change must still run the existing visibility path.
        session.setHiddenByUser(true,false);notifications=0;prepared=false;
        target.saved["hidden"]=true;expansion.begin(target,&main);pump(160);
        check(!session.hiddenByUser() && notifications==1,"expanding a hidden panel still reveals and notifies once");
        expansion.restore();pump(20);
        check(session.hiddenByUser() && notifications==2,"restore reinstates a genuinely hidden panel and notifies once");
        session.changed={};session.dock();
    }
    if(prior.isNull())qunsetenv("UNBOUND_TEST_HIDDEN_HOSTS");else qputenv("UNBOUND_TEST_HIDDEN_HOSTS",prior);
}
}
