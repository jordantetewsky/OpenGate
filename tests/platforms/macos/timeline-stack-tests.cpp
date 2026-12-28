// SPDX-License-Identifier: MIT
#include "../../../src/core/timelinetabdrag.h"
#include "../../../src/platforms/macos/nativetimelinetabs.h"
#include "../../../src/core/timelineattachedpresentation.h"
#include <QApplication>
#include <QGraphicsView>
#include <QPushButton>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <cassert>
#include <cstdio>

using namespace Unbound;
namespace {
struct Pane : QWidget {
    QTabBar bar;
    QGraphicsScene scene;
    QGraphicsView view{&scene};
    QUuid uid;
    Pane(QSplitter &owner,QUuid id):QWidget(&owner),uid(id) {
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(0,0,0,0);
        layout->addWidget(&bar);
        layout->addWidget(&view);
        bar.addTab("Timeline");
        bar.setMovable(true);
        view.setObjectName("m_TiTimelineView");
        owner.addWidget(this);
    }
};
void checkStripVisibility() {
    QWidget page;
    page.setAttribute(Qt::WA_DontShowOnScreen);
    QWidget timeline(&page);
    timeline.setObjectName("frameConformTimelines");
    QSplitter splitter(&timeline);
    splitter.setObjectName("timelineViewsSplitter");
    QWidget first,second;
    splitter.addWidget(&first);
    splitter.addWidget(&second);
    QWidget header1(&first),header2(&second);
    header1.setObjectName("frameHeaderContainer");
    header2.setObjectName("frameHeaderContainer");
    QWidget tabs1(&header1),tabs2(&header2);
    tabs1.setObjectName("timelineTabsHolder");
    tabs2.setObjectName("timelineTabsHolder");
    page.show();
    TimelineAttachedPresentation presentation;
    presentation.attach(&timeline,&page);
    presentation.restoreState({{"timeline_tabs_visible",false}});
    assert(header1.isHidden() && header2.isHidden());
    second.hide();
    presentation.restoreState({{"timeline_tabs_visible",true}});
    assert(!header1.isHidden() && !header2.isHidden() && second.isHidden());
    second.setParent(nullptr);
    presentation.restoreState({{"timeline_tabs_visible",false}});
    assert(header1.isHidden() && !header2.isHidden());
}
void send(QTabBar &bar,QEvent::Type type,QPoint global) {
    const bool move=type==QEvent::MouseMove;
    QMouseEvent event(type,bar.mapFromGlobal(global),global,move?Qt::NoButton:Qt::LeftButton,
                      type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(&bar,&event);
}
void drag(Pane &source,QPoint target,bool cancel=false) {
    auto &bar=source.bar;
    const auto origin=bar.mapToGlobal(bar.tabRect(0).center());
    send(bar,QEvent::MouseButtonPress,origin);
    send(bar,QEvent::MouseMove,target);
    if(cancel) {
        QKeyEvent key(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
        QApplication::sendEvent(&bar,&key);
    }
    send(bar,QEvent::MouseButtonRelease,target);
    QApplication::processEvents();
}
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    checkStripVisibility();
    QTemporaryDir dir;
    const auto project=QUuid::createUuid(),otherProject=QUuid::createUuid();
    const auto a=QUuid::createUuid(),b=QUuid::createUuid(),c=QUuid::createUuid();
    const auto identify=[](QWidget *pane){return static_cast<Pane *>(pane)->uid;};
    QSplitter root(Qt::Vertical);
    root.setAttribute(Qt::WA_DontShowOnScreen);
    root.resize(1100,800);
    Pane source(root,a),target(root,b);
    root.show();
    app.processEvents();
    TimelineStackLayout layout(identify,dir.path());
    layout.attach(&root,project);
    TimelineTabDrag input(layout);
    input.watch(&source.bar);
    input.watch(&target.bar);
    const auto edge=[&](Pane &pane,DropPlacement placement) {
        const auto rect=pane.rect();
        QPoint local=rect.center();
        if(placement==DropPlacement::Left)local.setX(2);
        if(placement==DropPlacement::Right)local.setX(rect.right()-2);
        if(placement==DropPlacement::Above)local.setY(2);
        if(placement==DropPlacement::Below)local.setY(rect.bottom()-2);
        return pane.mapToGlobal(local);
    };
    auto *originalScene=source.view.scene();
    const auto originalParent=source.view.parentWidget();
    drag(source,edge(target,DropPlacement::Right),true);
    assert(root.widget(0)==&source && root.orientation()==Qt::Vertical);
    int tabClicks=0;
    QObject::connect(&source.bar,&QTabBar::tabBarClicked,[&](int){++tabClicks;});
    const auto start=source.bar.mapToGlobal(source.bar.tabRect(0).center());
    send(source.bar,QEvent::MouseButtonPress,start);
    send(source.bar,QEvent::MouseButtonRelease,start);
    assert(tabClicks==1);
    const auto destination=edge(target,DropPlacement::Right);
    send(source.bar,QEvent::MouseButtonPress,start);
    const auto initialGeometry=target.geometry();
    for(int i=0;i<1000;++i)send(source.bar,QEvent::MouseMove,destination+QPoint(0,i%10));
    assert(target.geometry()==initialGeometry && root.count()==2);
    assert(target.findChildren<QWidget *>("openGateTimelineDropPreview").size()==1);
    layout.flush();
    assert(QDir(dir.path()).entryList(QDir::Files).isEmpty());
    send(source.bar,QEvent::MouseButtonRelease,destination);
    app.processEvents();
    assert(root.count()==2 && root.widget(1)==&source && root.orientation()==Qt::Horizontal);
    assert(layout.orient(Qt::Vertical) && root.orientation()==Qt::Vertical);
    assert(layout.orient(Qt::Horizontal) && root.orientation()==Qt::Horizontal);
    assert(source.view.scene()==originalScene && source.view.parentWidget()==originalParent);
    drag(source,edge(target,DropPlacement::Above));
    assert(root.widget(0)==&source && root.orientation()==Qt::Vertical);
    drag(source,edge(target,DropPlacement::Below));
    assert(root.widget(1)==&source && root.orientation()==Qt::Vertical);
    drag(source,edge(target,DropPlacement::Left));
    assert(root.widget(0)==&source && root.orientation()==Qt::Horizontal);
    auto *button=new QPushButton("×",&source.bar);
    source.bar.setTabButton(0,QTabBar::LeftSide,button);
    int clicks=0;
    QObject::connect(button,&QPushButton::clicked,[&]{++clicks;});
    button->click();
    assert(clicks==1);
    const auto control=button->mapToGlobal(button->rect().center());
    send(source.bar,QEvent::MouseButtonPress,control);
    send(source.bar,QEvent::MouseMove,edge(target,DropPlacement::Below));
    send(source.bar,QEvent::MouseButtonRelease,edge(target,DropPlacement::Below));
    app.processEvents();
    assert(root.orientation()==Qt::Horizontal && root.widget(0)==&source);
    const auto origin=source.bar.mapToGlobal(source.bar.tabRect(0).center());
    send(source.bar,QEvent::MouseButtonPress,origin);
    send(source.bar,QEvent::MouseMove,edge(target,DropPlacement::Below));
    send(source.bar,QEvent::MouseButtonRelease,edge(target,DropPlacement::Above));
    app.processEvents();
    assert(root.orientation()==Qt::Horizontal && root.count()==2);
    target.bar.addTab("Second");
    const auto oldTab=target.bar.mapToGlobal(target.bar.tabRect(0).center());
    const auto newTab=target.bar.mapToGlobal(target.bar.tabRect(1).center());
    send(target.bar,QEvent::MouseButtonPress,oldTab);
    for(int i=1;i<=10;++i)send(target.bar,QEvent::MouseMove,oldTab+(newTab-oldTab)*i/10);
    send(target.bar,QEvent::MouseButtonRelease,newTab);
    assert(target.bar.tabText(0)=="Second");
    drag(target,edge(source,DropPlacement::Below));
    assert(root.orientation()==Qt::Horizontal && root.widget(0)==&source);
    target.bar.removeTab(0);
    layout.flush();
    QSplitter next(Qt::Vertical);
    next.setAttribute(Qt::WA_DontShowOnScreen);
    next.resize(1100,800);
    Pane reopenedTarget(next,b);
    next.show();
    app.processEvents();
    TimelineStackLayout restored(identify,dir.path());
    restored.attach(&next,otherProject);
    assert(next.orientation()==Qt::Vertical && next.widget(0)==&reopenedTarget);
    restored.attach(&next,project);
    restored.settle(false);
    assert(restored.missing()==QList<QUuid>{a});
    Pane reopenedSource(next,a);
    app.processEvents();
    restored.settle(false);
    assert(restored.missing().isEmpty());
    assert(next.orientation()==Qt::Horizontal && next.widget(0)==&reopenedSource);
    reopenedTarget.setParent(nullptr);
    restored.settle(true);
    restored.flush();
    QSplitter afterClose(Qt::Vertical);
    afterClose.resize(1100,800);
    Pane current(afterClose,a),newView(afterClose,c);
    afterClose.show();
    app.processEvents();
    TimelineStackLayout reload(identify,dir.path());
    reload.attach(&afterClose,project);
    assert(reload.missing().isEmpty());
    assert(afterClose.count()==2 && afterClose.widget(1)==&newView && afterClose.orientation()==Qt::Vertical);
    assert(!reload.place(&current,&current,DropPlacement::Right));
    Pane removed(afterClose,b);
    app.processEvents();
    reload.settle(false);
    assert(afterClose.orientation()==Qt::Vertical && afterClose.widget(2)==&removed);
    QSplitter single(Qt::Vertical);
    single.setAttribute(Qt::WA_DontShowOnScreen);
    single.resize(1100,800);
    Pane shared(single,a);
    shared.bar.addTab("Source");
    shared.bar.setTabData(0,b);
    shared.bar.setTabData(1,a);
    single.show();
    app.processEvents();
    TimelineStackLayout splitLayout(identify,dir.path());
    splitLayout.attach(&single,otherProject);
    TimelineTabDrag splitInput(splitLayout);
    splitInput.watch(&shared.bar);
    int transfers=0;
    splitInput.split=[&](QTabBar *bar,int index,QWidget *anchor,DropPlacement placement){
        assert(bar==&shared.bar && index==0 && anchor==&shared && placement==DropPlacement::Right);
        ++transfers;
    };
    // The window manager can position a new splitter after its first event
    // cycle. Resolve the screen edge for each independent gesture.
    const auto right=[&]{return edge(shared,DropPlacement::Right);};
    drag(shared,right(),true);
    assert(!transfers);
    const auto tab=shared.bar.mapToGlobal(shared.bar.tabRect(0).center());
    send(shared.bar,QEvent::MouseButtonPress,tab);
    send(shared.bar,QEvent::MouseMove,right());
    send(shared.bar,QEvent::MouseButtonRelease,right());
    shared.bar.setTabData(0,c);
    app.processEvents();
    assert(!transfers);
    drag(shared,right());
    assert(transfers==1 && single.count()==1);
    splitInput.split=[&](QTabBar *bar,int index,QWidget *,DropPlacement){
        assert(index==1 && bar->tabData(index)==c);
        ++transfers;
    };
    send(shared.bar,QEvent::MouseButtonPress,shared.bar.mapToGlobal(shared.bar.tabRect(0).center()));
    shared.bar.moveTab(0,1);
    send(shared.bar,QEvent::MouseMove,right());
    send(shared.bar,QEvent::MouseButtonRelease,right());
    app.processEvents();
    assert(transfers==2);
    splitInput.canSplit=[](QTabBar *,int){return false;};
    send(shared.bar,QEvent::MouseButtonPress,shared.bar.mapToGlobal(shared.bar.tabRect(0).center()));
    send(shared.bar,QEvent::MouseMove,right());
    auto *preview=shared.findChild<QWidget *>("openGateTimelineDropPreview");
    assert(!preview || !preview->isVisible());
    send(shared.bar,QEvent::MouseButtonRelease,right());
    app.processEvents();
    assert(transfers==2);
    NativeTimelineTabs native(splitLayout);
    native.split(&shared.bar,0,&shared,DropPlacement::Right);
    assert(!native.busy() && shared.bar.count()==2);
    std::puts("PASS: four edges, 1000 moves, clicks, reorder, shared strip, stale drop, scene ownership, delayed restore and close");
}
