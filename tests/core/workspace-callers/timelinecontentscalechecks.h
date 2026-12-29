// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/panelcontentscale.h"
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QPushButton>
#include <QVBoxLayout>
namespace OpenGateTest {
template<class Check> void timelinePaneScaleChecks(Check check) {
    using namespace Unbound;
    QWidget timeline;
    timeline.setObjectName("frameConformTimelines");
    timeline.setAttribute(Qt::WA_DontShowOnScreen);
    auto *layout=new QVBoxLayout(&timeline);
    auto *splitter=new QSplitter(Qt::Horizontal,&timeline);
    layout->addWidget(splitter);
    QGraphicsScene scenes[2];
    QTabBar *tabs[2];
    QGraphicsView *views[2];
    for(int i=0;i<2;++i) {
        auto *pane=new QWidget(splitter);
        auto *column=new QVBoxLayout(pane);
        auto *holder=new QWidget(pane);
        holder->setObjectName("timelineTabsHolder");
        auto *row=new QHBoxLayout(holder);
        tabs[i]=new QTabBar(holder);
        tabs[i]->addTab("Sequence");
        row->addWidget(tabs[i]);
        column->addWidget(holder);
        views[i]=new QGraphicsView(&scenes[i],pane);
        views[i]->setObjectName("m_TiTimelineView");
        column->addWidget(views[i]);
    }
    timeline.resize(1200,480);
    timeline.show();
    QApplication::processEvents();
    const auto project=QUuid::createUuid(),a=QUuid::createUuid(),b=QUuid::createUuid();
    PanelContentScale scale;
    check(scale.apply(&timeline),"manage both native views");
    auto *first=TimelinePaneControls::forView(views[0]);
    auto *second=TimelinePaneControls::forView(views[1]);
    if(!first || !second){check(false,"each view has a scale owner");return;}
    using Role=TimelinePlayhead::Role;
    first->present(tabs[0],project,a,Role::Program,true);
    second->present(tabs[1],project,b,Role::Source,true);
    auto *button=tabs[0]->parentWidget()->findChild<QToolButton *>("openGateTimelinePaneScale");
    if(!button){check(false,"scale is beside the native strip");return;}
    auto *menu=button->menu();
    menu->aboutToShow();
    for(auto *action:menu->actions())if(action->text()=="150%")action->trigger();
    auto factor=[&](int i){return dynamic_cast<TimelineContentViewport *>(views[i]->parentWidget())->contentScale();};
    check(factor(0)==1.5 && factor(1)==1. && button->text()=="150%","selecting a percentage affects only its timeline");
    const auto saved=scale.snapshot();
    first->present(tabs[0],project,b,Role::Parked,true);
    second->present(tabs[1],project,a,Role::Program,true);
    check(factor(0)==1. && factor(1)==1.5,"a switched timeline carries its size between panes");
    for(auto *action:menu->actions())if(action->text()=="200%")action->trigger();
    check(factor(0)==1. && factor(1)==1.5,"a stale popup cannot change a different timeline");
    second->present(tabs[1],QUuid::createUuid(),a,Role::Program,true);
    check(factor(1)==1.,"a new project has its own size");
    check(scale.suspend(),"return both views to their native parents");
    PanelContentScale restored;
    restored.restoreState(saved);
    check(restored.apply(&timeline),"reopen the saved stack");
    auto *reopened=TimelinePaneControls::forView(views[0]);
    if(!reopened){check(false,"restored view has controls");return;}
    reopened->present(tabs[0],project,a,Role::Program,true);
    check(factor(0)==1.5 && factor(1)==1.,"retain independent sizes after restart");
}
template<class Check> void timelineContentScaleChecks(Check check) {
    timelinePaneScaleChecks(check);
    QWidget timeline;
    timeline.setObjectName("frameConformTimelines");
    timeline.setAttribute(Qt::WA_DontShowOnScreen);
    auto layout = new QVBoxLayout(&timeline);
    QPushButton toolbar("Native tools"); toolbar.setFixedHeight(31); layout->addWidget(&toolbar);
    QGraphicsScene scene;
    auto item = scene.addRect(QRectF(-100, -50, 200, 100));
    auto view = new QGraphicsView(&scene, &timeline);
    view->setObjectName("m_TiTimelineView"); layout->addWidget(view);
    timeline.resize(700, 400); timeline.show(); QApplication::processEvents();
    const auto toolbarFont = toolbar.font(), baselineFont = view->font();
    const auto baseline = view->transform();
    const auto rect = item->rect();
    Unbound::PanelContentScale scale;
    for (double factor : {1., 2., .8, 1.5, 3.}) {
        scale.setValue(factor);
        check(scale.apply(&timeline), "Timeline content uses the coherent viewport on ordinary launch");
        for (int i = 0; i < 6; ++i) QApplication::processEvents();
        check(view->scene() == &scene && view->transform() == baseline && item->rect() == rect && view->font() == baselineFont,
              "content size never changes the native scene transform, item geometry or fonts");
        check(toolbar.height() == 31 && toolbar.font() == toolbarFont, "Timeline toolbar stays compact");
    }
    QGraphicsScene stackedScene;
    auto stacked = new QGraphicsView(&stackedScene, &timeline);
    stacked->setObjectName("m_TiTimelineView"); layout->addWidget(stacked); stacked->show();
    for (int i = 0; i < 12; ++i) QApplication::processEvents();
    check(timeline.findChildren<QWidget *>("openGateTimelineContentViewport").size() == 2,
          "newly created stacked view receives the same coherent content presentation");
    check(scale.suspend() && view->parentWidget() == &timeline && view->transform() == baseline && scale.value() == 3.,
          "native return restores source ownership while retaining content preference");
    scale.setValue(1.);
    check(scale.apply(&timeline) && !timeline.findChildren<QWidget *>("openGateTimelineContentViewport").isEmpty(),
          "reset to 100 percent retains draggable header controls");
    QPushButton trayToggle("Show Keyframe Tray", &timeline);
    trayToggle.setObjectName("btnShowKeyframeTray");
    trayToggle.setCheckable(true);
    layout->insertWidget(1, &trayToggle);
    QWidget tray(&timeline);
    layout->addWidget(&tray);
    tray.setFixedHeight(72);
    tray.hide();
    trayToggle.show();
    int nativeTrayCalls = 0;
    bool keptPresentationOnPress = false;
    QObject::connect(&trayToggle, &QAbstractButton::pressed, &tray, [&] {
        if (!trayToggle.isChecked())
            keptPresentationOnPress = view->parentWidget() != &timeline && timeline.updatesEnabled();
    });
    QObject::connect(&trayToggle, &QAbstractButton::clicked, &tray, [&](bool checked) {
        ++nativeTrayCalls;
        tray.setVisible(checked && view->parentWidget() == &timeline);
    });
    check(scale.apply(&timeline), "the restored Timeline discovers its native tray toggle");
    trayToggle.click();
    QApplication::processEvents();
    check(keptPresentationOnPress, "mouse-down alone does not switch or blank the Timeline view");
    check(nativeTrayCalls == 1 && tray.isVisible() && tray.height() == 72 && timeline.updatesEnabled() &&
              view->parentWidget() == &timeline && stacked->parentWidget() == &timeline &&
              timeline.findChildren<QWidget *>("openGateTimelineContentViewport").isEmpty(),
          "one native button click opens a full-height tray with the original Timeline views");
    check(scale.setValue(1.5) && scale.apply(&timeline) && view->parentWidget() == &timeline,
          "changing the saved scale while the tray is open preserves the original Timeline layout");
    trayToggle.click();
    for (int i = 0; i < 6; ++i) QApplication::processEvents();
    check(nativeTrayCalls == 2 && tray.isHidden() && scale.value() == 1.5 && timeline.updatesEnabled() &&
              timeline.findChildren<QWidget *>("openGateTimelineContentViewport").size() == 2 &&
              view->scene() == &scene,
          "closing the tray restores the same stacked scenes and the retained scale");
    check(scale.suspend(), "final native restoration succeeds");
}
}
