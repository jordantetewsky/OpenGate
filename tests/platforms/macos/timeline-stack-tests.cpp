// SPDX-License-Identifier: MIT
#include "../../../src/core/timelinetabdrag.h"
#include "../../../src/platforms/macos/nativetimelinetabs.h"
#include "../../../src/platforms/macos/nativetimelinecapacity.h"
#include "../../../src/platforms/macos/nativetimelineadd.h"
#include "../../../src/platforms/macos/nativetimelineswitch.h"
#include "../../../src/core/nativetabviewport.h"
#include "../../../src/platforms/macos/nativetimelineplayheads.h"
#include "../../../src/platforms/macos/nativeeditmarkerprojection.h"
#include "timelineplayheadfixture.h"
#include "timelinedestinationchecks.h"
#include "../../../src/core/timelineattachedpresentation.h"
#include "../../../src/core/timelinelayoutmenu.h"
#include <QApplication>
#include <QGraphicsView>
#include <QPushButton>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <cassert>
#include <cstdio>

using namespace Unbound;
using namespace OpenGateTimelineTest;
namespace {
void checkPlayheads() {
    using Role=TimelinePlayhead::Role;
    QSplitter root(Qt::Horizontal);
    root.setAttribute(Qt::WA_DontShowOnScreen);
    root.resize(1200,340);
    Pane a(root,QUuid::createUuid()),b(root,QUuid::createUuid()),c(root,QUuid::createUuid());
    QHash<QGraphicsView *,UiTiNeedleItem *> needles;
    for(auto *pane:{&a,&b,&c}) {
        pane->scene.setSceneRect(0,0,1800,260);
        pane->view.setAlignment(Qt::AlignLeft|Qt::AlignTop);
        auto *needle=new UiTiNeedleItem;
        pane->scene.addItem(needle);
        needle->setX(80+60*needles.size());
        needles.insert(&pane->view,needle);
        pane->scene.addRect(15,0,3,260)->setZValue(5);
    }
    auto *program=needles[&a.view],*source=needles[&b.view],*parked=needles[&c.view];
    program->role=Role::Program;
    source->role=Role::Source;
    root.show();
    QApplication::processEvents();
    NativeTimelinePlayheads playheads([&](QGraphicsView *view){return needles.value(view)->role;});
    playheads.attach(&root);
    playheads.watch(&c.bar);
    const auto pixels=[](Pane &pane,UiTiNeedleItem *needle) {
        const auto at=pane.view.mapFromScene(needle->pos()+QPointF(0,80));
        const auto image=pane.view.viewport()->grab().toImage();
        return image.pixelColor(at*image.devicePixelRatioF());
    };
    assert(pixels(a,program)==Qt::red && pixels(b,source)==Qt::blue && pixels(c,parked)==Qt::gray);
    const auto cursor=[](Pane &pane) {
        return NativeEditMarkerProjection(&pane.view).playhead(pane.scene.items());
    };
    assert(TimelinePlayhead::needle(c.scene.items())==parked);
    assert(TimelinePlayhead::visible(c.view,*parked));
    assert(qAbs(cursor(c).boundingRect().center().x()-c.view.mapFromScene(parked->pos()).x())<=1);
    const auto last=program->pos();
    program->role=Role::Parked;
    parked->role=Role::Program;
    c.bar.tabBarClicked(0);
    QApplication::processEvents();
    assert(program->pos()==last && pixels(a,program)==Qt::gray && pixels(c,parked)==Qt::red);
    assert(pixels(b,source)==Qt::blue);
    a.view.horizontalScrollBar()->setValue(800);
    QApplication::processEvents();
    assert(cursor(a).isEmpty() && !cursor(b).isEmpty() && !cursor(c).isEmpty());
    program->paints=0;
    program->role=Role::Source;
    source->role=Role::Parked;
    playheads.refresh();
    QApplication::processEvents();
    assert(program->paints==0 && pixels(b,source)==Qt::gray);
    a.view.horizontalScrollBar()->setValue(0);
    QApplication::processEvents();
    assert(pixels(a,program)==Qt::blue && program->pos()==last);
    root.setSizes({280,440,480});
    root.setOrientation(Qt::Vertical);
    root.resize(600,960);
    QApplication::processEvents();
    assert(pixels(a,program)==Qt::blue && pixels(b,source)==Qt::gray && pixels(c,parked)==Qt::red);
    b.hide();
    playheads.refresh();
    assert(cursor(b).isEmpty() && !cursor(a).isEmpty() && !cursor(c).isEmpty());
}
void drag(Pane &source,QPoint target,bool cancel=false);
void send(QWidget &bar,QEvent::Type type,QPoint global);
void checkMediaPoolSwitch() {
    QTemporaryDir dir;
    TestTabs access;
    QSplitter root(Qt::Horizontal);
    root.setAttribute(Qt::WA_DontShowOnScreen);
    root.resize(1000,500);
    const auto three=QUuid::createUuid(),four=QUuid::createUuid();
    Pane a(root,three),b(root,QUuid::createUuid());
    access.programPane=&a;
    auto *tab=new QObject(&a.bar);
    tab->setProperty("id",three);
    a.bar.setTabData(0,QVariant::fromValue(tab));
    a.bar.setTabText(0,"Timeline 3");
    b.bar.setTabText(0,"Sibling");
    root.show();
    QApplication::processEvents();
    NativeTabViewport scrolling(&root);
    assert(scrolling.attach(&a.bar));
    TimelineStackLayout layout([&](QWidget *pane){return access.identity(pane);},dir.path());
    layout.attach(&root,access.projectId);
    NativeTimelineSwitch switching(layout,access);
    QWidget pool;
    pool.setObjectName("frameEditPageMediaPool");
    QWidget row(&pool);
    QMouseEvent open(QEvent::MouseButtonDblClick,{3,3},Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    const auto change=[&](QUuid id,const QString &name) {
        switching.observe(&row,&open);
        a.uid=id;
        a.setProperty("title",name);
        QApplication::processEvents();
        assert(a.bar.tabText(a.bar.currentIndex())==name);
        assert(access.sequence(access.tabObject(&a.bar,a.bar.currentIndex()))==id);
        assert(b.bar.tabText(0)=="Sibling" && b.bar.currentIndex()==0);
    };
    change(four,"Timeline 4");
    assert(access.switches==1 && a.bar.count()==1);
    change(three,"Timeline 3");
    assert(access.switches==2);
    // A native switch that already selected the right timeline only needs
    // the label checked. It must never cause a second native command.
    tab->setProperty("id",four);
    change(four,"Timeline 4");
    assert(access.switches==2);
    tab->setProperty("id",three);
    change(three,"Timeline 3");
    assert(access.switches==2);
    auto *second=new QObject(&a.bar);
    second->setProperty("id",four);
    a.bar.setTabData(a.bar.addTab("Timeline 4"),QVariant::fromValue(second));
    change(four,"Timeline 4");
    assert(access.switches==3 && a.bar.currentIndex()==1 && a.bar.count()==2);
    a.bar.moveTab(1,0);
    change(three,"Timeline 3");
    assert(access.switches==4 && a.bar.currentIndex()==1);
    a.setProperty("title","Renamed");
    assert(switching.refreshTitle(&a) && a.bar.tabText(1)=="Renamed");
    assert(access.switches==4 && access.selections==0);
    switching.observe(&row,&open);
    QApplication::processEvents();
    a.uid=four;
    a.setProperty("title","Timeline 4");
    QEventLoop loop;
    QTimer::singleShot(150,&loop,&QEventLoop::quit);
    loop.exec();
    assert(access.switches==5 && a.bar.currentIndex()==0);
    assert(b.bar.tabText(0)=="Sibling");
    switching.observe(&row,&open);
    access.projectId=QUuid::createUuid();
    a.uid=three;
    QApplication::processEvents();
    assert(access.switches==5 && a.bar.currentIndex()==0);
}
void checkManagedCapacity() {
    struct ManagedAccess : TestTabs {
        bool verified=false;
        QUuid sibling=QUuid::createUuid();
        bool ownsAddView(QWidget *,QAbstractButton *) const override {return verified;}
        QHash<QUuid,int> choices() const override {return {{sequenceId,4},{sibling,7}};}
        bool select(QObject *tab,int index) const override {
            auto *bar=static_cast<QTabBar *>(tab->parent());
            auto *pane=static_cast<Pane *>(bar->parentWidget());
            pane->uid=choices().key(index);
            tab->setProperty("id",pane->uid);
            bar->setTabText(bar->currentIndex(),"Timeline");
            return !pane->uid.isNull();
        }
        bool activate(QTabBar *bar,int index,const QUuid &id) const override {
            if(sequence(tabObject(bar,index))!=id)return false;
            bar->setCurrentIndex(index);
            static_cast<Pane *>(bar->parentWidget())->uid=id;
            return true;
        }
    } access;
    QTemporaryDir dir;
    QWidget page;
    page.setAttribute(Qt::WA_DontShowOnScreen);
    page.setObjectName("WStackPage_Conform");
    page.resize(1000,600);
    auto *nativeLayout=new QVBoxLayout(&page);
    auto *container=new QWidget(&page);
    container->setObjectName("frameEditPageWidgetsContainer");
    container->setMinimumHeight(150);
    container->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    nativeLayout->addWidget(container);
    auto *host=new QWidget(&page);
    host->setObjectName("frameConformTimelines");
    auto *row=new QVBoxLayout(host);
    auto *toolbar=new QWidget(host);
    toolbar->setObjectName("frameEditToolbarTop");
    toolbar->setFixedHeight(42);
    row->addWidget(toolbar);
    QSplitter root(Qt::Vertical,host);
    root.setObjectName("timelineViewsSplitter");
    row->addWidget(&root);
    Pane a(root,access.sequenceId);
    auto *tab=new QObject(&a.bar);
    tab->setProperty("id",a.uid);
    a.bar.setTabData(0,QVariant::fromValue(tab));
    QPushButton add(&a);
    add.setObjectName("btnAddNewTimelineView");
    add.setEnabled(false);
    page.show();
    NativeRootLayout lease;
    NativeTimelineCapacity capacity(access);
    NativeTimelineAdd adding(access);
    capacity.starting=[&](QSplitter *owner){adding.begin(owner);};
    capacity.finished=[&](QSplitter *owner){adding.recover(owner);};
    capacity.update(&root,&page);
    assert(!add.isEnabled());
    assert(lease.mount(&page,host).isEmpty());
    lease.preserveNativeVisibility();
    QApplication::processEvents();
    container->resize(container->width(),150);
    const auto parkedSize=container->size();
    assert(NativeRootLayout::ownsParkedWidget(container,&page));
    assert(container->parentWidget()->isVisible());
    assert(!container->parentWidget()->mask().intersects(container->parentWidget()->rect()));
    capacity.update(&root,&page);
    assert(!add.isEnabled());
    access.verified=true;
    root.setFixedHeight(210);
    capacity.update(&root,&page);
    assert(!add.isEnabled());
    root.setFixedHeight(480);
    capacity.update(&root,&page);
    assert(add.isEnabled());
    root.setFixedHeight(210);
    capacity.update(&root,&page);
    assert(!add.isEnabled());
    root.setFixedHeight(480);
    capacity.update(&root,&page);
    assert(add.isEnabled());
    root.setEnabled(false);
    capacity.update(&root,&page);
    root.setEnabled(true);
    assert(!add.isEnabled());
    capacity.update(&root,&page);
    assert(add.isEnabled());
    TimelineStackLayout layout([&](QWidget *pane){return access.identity(pane);},dir.path());
    layout.attach(&root,access.projectId);
    NativeTimelineTabs tabs(layout,access);
    TimelineTabDrag dragger(layout);
    dragger.watch(&a.bar);
    dragger.canStartStack=[&](QTabBar *bar,int index){return tabs.canStartStack(bar,index);};
    dragger.split=[&](QTabBar *bar,int index,QWidget *anchor,DropPlacement edge){
        tabs.split(bar,index,anchor,edge);
    };
    std::unique_ptr<Pane> second;
    int clicks=0;
    bool replace=false;
    QObject::connect(&add,&QPushButton::clicked,[&]{
        ++clicks;
        // Reapply the original allocation and defer the native action.
        // A bare resize is lost when the parked layout runs again.
        container->resize(parkedSize);
        QTimer::singleShot(0,&add,[&]{
            const int budget=(container->contentsRect().height()-1)*3/4-toolbar->height()-21;
            if(budget<=2*173+1 || replace) {
                a.bar.removeTab(1);
                a.bar.setTabText(0,"Select Timeline");
                tab->setProperty("id",QUuid{});
                a.uid={};
                return;
            }
            second=std::make_unique<Pane>(root,QUuid{});
            second->show();
        });
    });
    const auto right=[&]{return a.mapToGlobal({a.width()-2,a.height()/2});};
    drag(a,right(),true);
    assert(!clicks && !second);
    drag(a,right());
    QApplication::processEvents();
    QApplication::processEvents();
    assert(clicks==1 && tabs.settle() && root.orientation()==Qt::Horizontal);
    assert(container->size()==parkedSize && container->minimumHeight()==150);
    assert(root.widget(1)==&a && a.view.scene()==&a.scene && a.bar.count()==1);
    capacity.update(&root,&page);
    assert(!add.isEnabled());
    second.reset();
    root.setFixedHeight(480);
    capacity.update(&root,&page);
    assert(add.isEnabled());
    const auto click=add.mapToGlobal(add.rect().center());
    send(add,QEvent::MouseButtonPress,click);
    send(add,QEvent::MouseButtonRelease,click);
    QApplication::processEvents();
    QApplication::processEvents();
    assert(clicks==2 && root.count()==2 && !tabs.busy());
    assert(container->size()==parkedSize);
    second->uid=QUuid::createUuid();
    dragger.watch(&second->bar);
    drag(*second,root.mapToGlobal({root.width()+120,100}));
    assert(layout.floating(second.get()) && second->view.scene()==&second->scene);
    drag(*second,a.mapToGlobal({a.width()/2,a.height()-2}));
    assert(!layout.floating(second.get()) && root.widget(1)==second.get());
    assert(root.orientation()==Qt::Vertical && second->view.scene()==&second->scene);
    second.reset();
    capacity.update(&root,&page);
    auto *sibling=new QObject(&a.bar);
    sibling->setProperty("id",access.sibling);
    a.bar.setTabData(a.bar.addTab("Sibling"),QVariant::fromValue(sibling));
    replace=true;
    add.click();
    QApplication::processEvents();
    QApplication::processEvents();
    assert(clicks==3 && root.count()==1 && a.bar.count()==2 && a.bar.currentIndex()==0);
    assert(a.uid==access.sequenceId && access.sequence(access.tabObject(&a.bar,1))==access.sibling);
    assert(container->size()==parkedSize && container->minimumHeight()==150);
    adding.begin(&root);
    access.projectId=QUuid::createUuid();
    assert(!adding.recover(&root));
    capacity.release();
    assert(!add.isEnabled());
    assert(lease.restore());
}
void checkFirstSplit() {
    QTemporaryDir dir;
    TestTabs access;
    QWidget window;
    window.setAttribute(Qt::WA_DontShowOnScreen);
    window.resize(1000,500);
    QSplitter root(Qt::Vertical,&window);
    root.resize(1000,500);
    Pane a(root,access.sequenceId);
    auto *tab=new QObject(&a.bar);
    tab->setProperty("id",a.uid);
    a.bar.setTabData(0,QVariant::fromValue(tab));
    a.setProperty("title","Timeline 4");
    QPushButton add(&a);
    add.setObjectName("btnAddNewTimelineView");
    window.show();
    QApplication::processEvents();
    TimelineStackLayout layout([&](QWidget *pane){return access.identity(pane);},dir.path());
    layout.empty=[&](QWidget *pane){return access.empty(pane);};
    layout.attach(&root,access.projectId);
    NativeTimelineTabs tabs(layout,access);
    NativeTimelineSwitch switching(layout,access);
    assert(switching.refreshTitle(&a) && a.bar.tabText(0)=="Timeline 4");
    tab->setProperty("id",QUuid::createUuid());
    a.setProperty("title","Wrong owner");
    assert(!switching.refreshTitle(&a) && a.bar.tabText(0)=="Timeline 4");
    tab->setProperty("id",a.uid);
    std::unique_ptr<Pane> second;
    QObject::connect(&add,&QPushButton::clicked,[&]{
        assert(!second);
        second=std::make_unique<Pane>(root,QUuid{});
        second->bar.setTabText(0,"Select Timeline");
        second->show();
    });
    TimelineTabDrag dragger(layout);
    dragger.watch(&a.bar);
    dragger.canStartStack=[&](QTabBar *bar,int index){return tabs.canStartStack(bar,index);};
    dragger.split=[&](QTabBar *bar,int index,QWidget *anchor,DropPlacement edge){
        tabs.split(bar,index,anchor,edge);
    };
    const auto right=[&]{return a.mapToGlobal({a.width()-2,a.height()/2});};
    drag(a,right(),true);
    assert(!second);
    drag(a,right());
    assert(second && tabs.busy());
    assert(tabs.settle() && root.orientation()==Qt::Horizontal && root.widget(1)==&a);
    assert(!tabs.busy() && a.bar.count()==1 && a.view.scene()==&a.scene);
    second.reset();
    QApplication::processEvents();
    const auto outside=root.mapToGlobal({root.width()+100,100});
    dragger.detachTab=[&](QTabBar *bar,int index,QPoint at){tabs.floatTab(bar,index,at);};
    add.setEnabled(false);
    drag(a,outside);
    assert(!tabs.busy() && !layout.floating(&a) && a.isVisible());
    add.setEnabled(true);
    drag(a,outside);
    assert(tabs.busy() && second && !layout.floating(&a));
    QApplication::processEvents();
    assert(tabs.settle() && layout.floating(&a) && second->isVisible());
    assert(a.view.scene()==&a.scene && second->uid.isNull());
    layout.flush();
    layout.suspendFloats();
    second.reset();
    layout.settle(false);
    assert(layout.missing()==QList<QUuid>{QUuid{}});
    tabs.restore();
    QApplication::processEvents();
    assert(second && tabs.settle());
    layout.settle(false);
    assert(layout.floating(&a) && second->isVisible() && second->uid.isNull());
    TimelineLayoutMenu menu(layout);
    QMenu options;
    menu.prepare(options);
    auto *recover=options.findChild<QAction *>("openGateReturnTimelines");
    assert(recover && recover->isEnabled());
    recover->trigger();
    assert(!layout.floating(&a) && a.isVisible() && second->isVisible());
    second->uid=QUuid::createUuid();
    drag(a,outside);
    assert(layout.floating(&a) && !layout.detach(second.get(),outside));
    QMenu panels;
    panels.setObjectName("openGateShowPanel");
    panels.addAction("Timeline")->setObjectName("openGateShowPanel_frameConformTimelines");
    menu.preparePanels(panels);
    menu.preparePanels(panels);
    assert(panels.actions().size()==2 && panels.actions().last()->isEnabled());
    panels.actions().last()->trigger();
    assert(!layout.floating(&a) && !layout.floating(second.get()));
    drag(a,outside);
    assert(layout.floating(&a));
    second.reset();
    layout.settle(true);
    assert(!layout.floating(&a) && a.isVisible() && root.count()==1);
}
void checkScrolledTabTargets() {
    QTemporaryDir dir;
    QSplitter root(Qt::Vertical);
    root.setAttribute(Qt::WA_DontShowOnScreen);
    root.resize(620,490);
    Pane pane(root,QUuid::createUuid());
    pane.bar.setTabText(0,QString(160,'W'));
    auto *menu=new QPushButton("Select",&pane.bar);
    auto *close=new QPushButton("Close",&pane.bar);
    pane.bar.setTabButton(0,QTabBar::RightSide,menu);
    pane.bar.setTabButton(0,QTabBar::LeftSide,close);
    root.show();
    NativeTabViewport scrolling(&root);
    assert(scrolling.attach(&pane.bar));
    QApplication::processEvents();
    QApplication::processEvents();
    TimelineStackLayout layout([&](QWidget *){return pane.uid;},dir.path());
    layout.attach(&root,QUuid::createUuid());
    TimelineTabDrag dragger(layout);
    dragger.watch(&pane.bar);
    dragger.canStartStack=[](QTabBar *,int){return true;};
    int splits=0;
    dragger.split=[&](QTabBar *bar,int index,QWidget *anchor,DropPlacement edge){
        assert(bar==&pane.bar && index==0 && anchor==&pane && edge==DropPlacement::Right);
        ++splits;
    };
    auto *area=pane.findChild<QScrollArea *>("openGateTimelineTabViewport");
    assert(area && area->horizontalScrollBar()->maximum()>0);
    area->horizontalScrollBar()->setValue(area->horizontalScrollBar()->maximum());
    QApplication::processEvents();
    int selections=0;
    QObject::connect(menu,&QPushButton::clicked,[&]{++selections;});
    const auto arrow=menu->mapToGlobal(menu->rect().center());
    assert(area->viewport()->rect().contains(area->viewport()->mapFromGlobal(arrow)));
    send(*menu,QEvent::MouseButtonPress,arrow);
    send(*menu,QEvent::MouseButtonRelease,arrow);
    assert(selections==1 && !splits);
    area->horizontalScrollBar()->setValue(0);
    QApplication::processEvents();
    const auto body=pane.bar.mapToGlobal({pane.width()/2,pane.bar.height()/2});
    const auto edge=pane.mapToGlobal({pane.width()-2,pane.bar.height()/2});
    // The unscrolled portion of the bar extends past the right edge. A
    // pointer outside the visible strip must still reach the drop target.
    const auto outside=pane.mapToGlobal({pane.width()+40,pane.bar.height()/2});
    send(pane.bar,QEvent::MouseButtonPress,body);
    send(pane.bar,QEvent::MouseMove,outside);
    send(pane.bar,QEvent::MouseMove,edge);
    send(pane.bar,QEvent::MouseButtonRelease,edge);
    QApplication::processEvents();
    assert(splits==1 && selections==1);
}
void checkNativeTransfer() {
    QTemporaryDir dir;
    TestTabs access;
    QSplitter root(Qt::Horizontal);
    root.setAttribute(Qt::WA_DontShowOnScreen);
    root.resize(1000,400);
    Pane a(root,access.sequenceId),b(root,QUuid::createUuid());
    for(auto *pane:{&a,&b}) {
        auto *tab=new QObject(&pane->bar);
        tab->setProperty("id",pane->uid);
        pane->bar.setTabData(0,QVariant::fromValue(tab));
    }
    root.show();
    QApplication::processEvents();
    TimelineStackLayout layout([&](QWidget *pane){return access.identity(pane);},dir.path());
    layout.attach(&root,access.projectId);
    NativeTimelineTabs tabs(layout,access);
    TimelineTabDrag input(layout);
    input.watch(&a.bar);
    input.watch(&b.bar);
    input.merge=[&](QTabBar *bar,int index,QWidget *target,int insertion){tabs.merge(bar,index,target,insertion);};
    QWidget sourceViewer;
    sourceViewer.setAttribute(Qt::WA_DontShowOnScreen);
    sourceViewer.setGeometry(root.mapToGlobal({root.width()+20,0}).x(),root.mapToGlobal({0,0}).y(),240,260);
    sourceViewer.show();
    input.viewerAt=[&](QPoint point)->QWidget * {
        return sourceViewer.rect().contains(sourceViewer.mapFromGlobal(point))?&sourceViewer:nullptr;
    };
    input.loadSource=[&](QTabBar *bar,int index){assert(tabs.loadSource(bar,index));};
    drag(a,sourceViewer.mapToGlobal(sourceViewer.rect().center()));
    assert(access.loaded==a.uid && root.count()==2 && a.bar.count()==1);
    QPushButton close(&a);
    close.setObjectName("btnCloseTimelineView");
    close.show();
    int closed=0;
    QObject::connect(&close,&QPushButton::clicked,[&]{++closed;});
    drag(a,b.mapToGlobal(b.rect().center()));
    assert(tabs.busy() && b.bar.count()==2 && !closed);
    assert(tabs.settle() && access.selections==1 && !closed);
    assert(!tabs.settle() && !closed);
    b.uid=a.uid;
    assert(tabs.settle() && closed==1 && !tabs.busy());
    assert(access.sequence(access.tabObject(&b.bar,1))==a.uid);
    drag(a,b.mapToGlobal(b.rect().center()));
    assert(!tabs.busy() && b.bar.count()==2 && closed==1);

    // A shared strip can transfer one tab to an existing strip even with
    // no spare view capacity. The other tab must stay in its original pane.
    const auto sibling=QUuid::createUuid();
    auto *other=new QObject(&a.bar);
    other->setProperty("id",sibling);
    a.bar.setTabData(a.bar.addTab("Sibling"),QVariant::fromValue(other));
    b.uid=access.sequence(access.tabObject(&b.bar,0));
    b.bar.removeTab(1);
    b.bar.setCurrentIndex(0);
    input.canSplit=[&](QTabBar *bar,int index){return tabs.canSplit(bar,index);};
    int removed=0;
    QObject::connect(&a.bar,&QTabBar::tabCloseRequested,[&](int index){
        assert(index==0 && b.uid==a.uid);
        ++removed;
        a.bar.removeTab(index);
    });
    QApplication::processEvents();
    const auto first=b.bar.tabRect(0);
    input.split=[&](QTabBar *bar,int index,QWidget *anchor,DropPlacement edge){tabs.split(bar,index,anchor,edge);};
    assert(!tabs.canSplit(&a.bar,0));
    drag(a,b.bar.mapToGlobal({first.left()+first.width()/4,first.center().y()}));
    assert(tabs.busy() && b.bar.count()==2 && a.bar.count()==2 && !removed);
    assert(tabs.settle() && !removed);
    b.uid=a.uid;
    assert(tabs.settle() && removed==1 && closed==1);
    assert(access.sequence(access.tabObject(&b.bar,0))==a.uid);
    assert(access.sequence(access.tabObject(&a.bar,0))==sibling);
    b.bar.removeTab(1);
    b.uid={};
    b.bar.setTabText(0,"Select Timeline");
    auto *blank=access.tabObject(&b.bar,0);
    blank->setProperty("id",QUuid{});
    auto *returning=new QObject(&a.bar);
    returning->setProperty("id",a.uid);
    a.bar.setTabData(a.bar.insertTab(0,"Returning"),QVariant::fromValue(returning));
    a.bar.setCurrentIndex(0);
    drag(a,b.mapToGlobal(b.rect().center()));
    assert(tabs.busy() && b.bar.count()==1 && a.bar.count()==2);
    tabs.expire();
    assert(!tabs.busy() && b.bar.count()==1 && a.bar.count()==2);
    drag(a,b.mapToGlobal(b.rect().center()));
    assert(tabs.settle() && access.sequence(blank)==a.uid && removed==1);
    b.uid=a.uid;
    assert(tabs.settle() && removed==2 && b.bar.count()==1 && a.bar.count()==1);
}
void checkWindowTransfer() {
    QTemporaryDir dir;
    QWidget window;
    window.setAttribute(Qt::WA_DontShowOnScreen);
    window.resize(900,500);
    QSplitter root(Qt::Horizontal,&window);
    root.setGeometry(window.rect());
    Pane a(root,QUuid::createUuid()),b(root,QUuid::createUuid());
    window.show();
    QApplication::processEvents();
    const auto project=QUuid::createUuid();
    const auto identify=[](QWidget *pane){return static_cast<Pane *>(pane)->uid;};
    TimelineStackLayout layout(identify,dir.path());
    layout.attach(&root,project);
    TimelineTabDrag dragger(layout);
    dragger.watch(&a.bar);
    dragger.watch(&b.bar);
    int merges=0;
    dragger.merge=[&](QTabBar *bar,int index,QWidget *target,int insertion){
        assert(bar==&a.bar && index==0 && target==&b && insertion==-1);
        ++merges;
    };
    drag(a,b.mapToGlobal(b.rect().center()));
    assert(merges==1 && root.count()==2);
    const auto outside=root.mapToGlobal({root.width()+140,120});
    drag(a,outside,true);
    assert(!layout.floating(&a));
    drag(a,outside);
    assert(layout.floating(&a) && root.count()==2 && layout.paneAt(0)==&a);
    assert(a.window()!=&window && a.view.scene()==&a.scene && a.isVisible());
    assert(root.widget(0)->isHidden() && b.isVisible() && b.width()==root.width());
    layout.flush();
    layout.suspendFloats();
    assert(a.parentWidget()==&root && !layout.floating(&a));
    layout.settle(false);
    assert(layout.floating(&a));
    a.window()->close();
    QApplication::processEvents();
    assert(!layout.floating(&a) && a.parentWidget()==&root && a.view.scene()==&a.scene);
    drag(a,outside);
    assert(layout.floating(&a));
    drag(a,b.mapToGlobal({b.width()-2,b.height()/2}));
    assert(!layout.floating(&a) && root.widget(1)==&a && root.widget(0)==&b);
}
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
void send(QWidget &bar,QEvent::Type type,QPoint global) {
    const bool move=type==QEvent::MouseMove;
    QMouseEvent event(type,bar.mapFromGlobal(global),global,move?Qt::NoButton:Qt::LeftButton,
                      type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(&bar,&event);
}
void drag(Pane &source,QPoint target,bool cancel) {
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
    checkPlayheads();
    checkTimelineDestination();
    checkWindowTransfer();
    checkNativeTransfer();
    checkFirstSplit();
    checkManagedCapacity();
    checkScrolledTabTargets();
    checkMediaPoolSwitch();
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
    NativeTimelineTabAccess nativeAccess;
    NativeTimelineTabs native(splitLayout,nativeAccess);
    native.split(&shared.bar,0,&shared,DropPlacement::Right);
    assert(!native.busy() && shared.bar.count()==2);
    std::puts("PASS: four edges, 1000 moves, clicks, reorder, shared strip, stale drop, scene ownership, delayed restore and close");
}
