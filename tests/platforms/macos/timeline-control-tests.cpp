// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>
#include "timelinecontrol.h"
#include "../../../src/core/timelineprofilestrip.h"
#include "../../../src/core/grouppanelheader.h"
int main(int argc,char **argv) {
    qputenv("QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM","1");
    QApplication app(argc,argv); QTemporaryDir files; qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    int failures=0; auto check=[&](bool ok,const char *why) { if (!ok) { ++failures; std::fprintf(stderr,"FAIL: %s\n",why); } };
    QWidget main; main.setObjectName("UiMainWindow"); main.setAttribute(Qt::WA_DontShowOnScreen);
    auto outer=new QVBoxLayout(&main); auto timeline=new QWidget(&main); timeline->setObjectName("frameConformTimelines"); outer->addWidget(timeline);
    auto layout=new QVBoxLayout(timeline); auto toolbar=new QWidget(timeline); toolbar->setObjectName("frameEditToolbarTop"); layout->addWidget(toolbar);
    auto content=new QLabel("Timeline content",timeline); layout->addWidget(content);
    int calls=0; QObject owner;
    {
        Unbound::TimelineControl controls(&owner); controls.wire(timeline,[&] { ++calls; },[](QPoint) {});
        auto button=timeline->findChild<Unbound::NativeUndockButton *>("unboundTimelineUndock");
        check(button && button->drag,"Timeline has its own click/drag control");
        QWidget floatingTools; toolbar->setParent(&floatingTools);
        check(button && timeline->isAncestorOf(button),"toolbar separation cannot take Timeline control away");
        if (button) button->click(); QApplication::processEvents(); check(calls==1,"click dispatches once after native event closes");
        controls.wire(timeline,[&] { calls+=10; },[](QPoint) {});
        if (button) button->click(); QApplication::processEvents(); check(calls==11,"rewiring updates callback without duplicate connections");
        const auto profiles=[](QWidget *parent){return new QWidget(parent);};
        controls.wireProfiles(timeline,profiles);
        check(!timeline->findChild<QToolButton *>("unboundTimelineUndock"),"native mode removes the managed placement button");
        controls.wire(timeline,[&]{++calls;},[](QPoint){},profiles);
        check(timeline->findChildren<QToolButton *>("unboundTimelineUndock").size()==1,"managed return restores one placement button");
        layout->insertWidget(1,toolbar); check(timeline->isAncestorOf(toolbar),"reattached toolbar remains inside Timeline transfer subtree");
    }
    check(!timeline->findChild<QWidget *>("unboundTimelineHeader"),"controller teardown removes its own chrome");
    {
        QWidget alternate; auto horizontal=new QHBoxLayout(&alternate); horizontal->addWidget(new QLabel("Native content",&alternate));
        {
            Unbound::TimelineControl controls(nullptr); controls.wire(&alternate,[] {},[](QPoint) {});
            check(alternate.findChild<QToolButton *>("unboundTimelineUndock") && horizontal->direction()==QBoxLayout::TopToBottom,
                "single-content native horizontal container can expose the Timeline control");
        }
        check(horizontal->direction()==QBoxLayout::LeftToRight && horizontal->count()==1,
            "native layout direction and content count restore exactly on teardown");
    }
    {
        QString active="Default";
        using Source=Unbound::TimelineProfileStrip::Source;
        const auto accessor=[&](QWidget *parent){auto source=Source{"Keys",[&]{return active;},[]{return QList<QPair<QString,QString>>{{"Default","Default"},{"Other","Other"}};},[&](QString id){active=id;}};return new Unbound::TimelineProfileStrip(parent,{{source,source,source}});};
        QWidget wrapper;wrapper.resize(1000,100);Unbound::GroupPanelHeader header(&wrapper,"Timeline",[]{return 1.;},[](double){},[]{},[]{},{},accessor);
        header.bar->resize(1000,25);header.bar->show();wrapper.show();app.processEvents();
        auto *strip=header.bar->findChild<QWidget *>("openGateTimelineProfiles");check(strip && strip->findChildren<QFrame *>().size()==4,"Timeline header includes trailing and intervening dividers");
        auto *keys=strip->findChild<QToolButton *>("openGateTimelineProfile0");check(keys && keys->menu(),"Timeline profile selector exposes a menu");
        QMetaObject::invokeMethod(keys->menu(),"aboutToShow",Qt::DirectConnection);keys->menu()->actions().last()->trigger();check(active=="Other","Timeline menu uses the shared profile selection callback");
        active="Default";static_cast<Unbound::TimelineProfileStrip *>(strip)->refreshProfiles();check(keys->toolTip()=="Keys: Default","external active profile change refreshes the header immediately");
        strip->resize(200,24);app.processEvents();check(keys->isHidden(),"narrow profile strip uses overflow");
    }
    if (!failures) std::puts("PASS: independent Timeline control, toolbar attachment, click dispatch and teardown");
    return failures ? 1 : 0;
}
