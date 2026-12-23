// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QVBoxLayout>
#include <cstdio>
#include "../../../src/core/panellayoutsurface.h"
#include "../../../src/core/panellayoutproportions.h"
#include "../../../src/core/panellayoutsnapshot.h"
#include "../../../src/core/nativearrangementplan.h"
#include "../../../src/core/dockscopetargets.h"
#include "../../../src/core/pageworkspacestate.h"
#include "../../../src/core/panelplacement.h"

#include "tabpointerchecks.h"
#include "layoutupdatechecks.h"
#include "dividerperformancechecks.h"

int main(int argc,char **argv) {
    QApplication app(argc,argv);int failures=0;
    auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    using namespace Unbound;
    OpenGateTest::tabPointerChecks(check);
    OpenGateTest::dividerPerformanceChecks(check);
    OpenGateTest::layoutReconcileChecks(check);
    {
        QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.resize(500,300);
        QWidget viewport(&host);viewport.setGeometry(40,40,200,120);
        QWidget panel(&viewport);panel.setGeometry(0,0,400,220);panel.setProperty("groupPanel","clipped");
        QWidget title(&panel);title.setGeometry(0,0,400,28);registerDockTitle(&panel,&title);
        host.show();QApplication::processEvents();
        const auto inside=title.mapToGlobal(QPoint(80,14));
        const auto clipped=title.mapToGlobal(QPoint(220,14));
        check(selectDockScope({&panel},&host,inside).drop.placement!=DropPlacement::Tab,"visible clipped header cannot acquire an edge-adjacent tab target");
        const auto above=selectDockScope({&panel},&host,title.mapToGlobal(QPoint(80,1)));
        check(above.surface==&panel && above.drop.placement==DropPlacement::Above,"a registered panel header leaves its top edge available for splitting");
        check(!selectDockScope({&panel},&host,clipped).surface,"invisible header extension cannot claim a tab drop over its neighbor");
        check(!selectDockScope({&panel},&host,panel.mapToGlobal(QPoint(80,150))).surface,"clipped panel content cannot claim an invisible edge target");
    }
    {
        QWidget area;area.setAttribute(Qt::WA_DontShowOnScreen);area.resize(600,800);
        auto layout=new QVBoxLayout(&area);layout->setContentsMargins(0,0,0,0);
        auto split=new QSplitter(Qt::Vertical,&area);split->setHandleWidth(6);split->setChildrenCollapsible(false);layout->addWidget(split);
        auto viewers=new QWidget;viewers->setMinimumHeight(300);split->addWidget(viewers);
        auto tracks=new QWidget;tracks->setMinimumHeight(40);split->addWidget(tracks);
        split->setProperty("savedSizes",QVariantList{3,2});area.show();layout->activate();
        restorePanelLayoutProportions(split);
        auto sizes=split->sizes();
        check(qAbs(sizes[1]*5-(sizes[0]+sizes[1])*2)<=5,"recipe proportions survive unequal native content minima");
        split->setProperty("savedSizes",QVariantList{sizes[0],sizes[1]});
        restorePanelLayoutProportions(split);
        check(split->sizes()==sizes,"saved pixel divider positions restore exactly at the same extent");
        area.resize(600,1000);layout->activate();restorePanelLayoutProportions(split);sizes=split->sizes();
        check(qAbs(sizes[1]*5-(sizes[0]+sizes[1])*2)<=10,"saved layout proportions adapt to a different available height");
        viewers->setMinimumHeight(850);restorePanelLayoutProportions(split);
        check(viewers->height()>=850&&tracks->height()>=40,"proportional layout preserves real native content minimum sizes");
    }
    const QJsonObject source{{"panel","source"}},program{{"panel","program"}},mixer{{"panel","mixer"}},timeline{{"panel","timeline"}};
    const auto column=splitGroupTree(program,mixer,Qt::Vertical);
    auto tree=splitGroupTree(splitGroupTree(column,source,Qt::Orientation(0)),timeline,Qt::Horizontal);
    const auto key=groupSectionTarget(column);
    const auto section=insertGroupTree(tree,{{"panel","inspector"}},key,Qt::Horizontal,true);
    const auto leaf=insertGroupTree(tree,{{"panel","inspector"}},"program",Qt::Horizontal,true);
    check(section!=leaf&&groupTreeHasTarget(tree,key),"individual and section insertion retain distinct scopes");
    check(insertGroupTree(tree,source,"missing",Qt::Horizontal,true)==tree,"stale targets leave the arrangement untouched");
    const auto removed=removeGroupLeaf(tree,"mixer");QStringList names;
    check(groupTreeNames(removed,names)&&!names.contains("mixer")&&names.contains("program"),"removal reclaims a branch while retaining sibling identity");
    QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.resize(1000,800);auto layout=new QVBoxLayout(&host);
    QHash<QString,QWidget *> widgets;
    for(const auto &id:{"source","program","mixer","timeline"}){auto widget=new QWidget(&host);widget->setProperty("groupPanel",id);widget->setMinimumSize(80,80);widgets[id]=widget;}
    int selections=0,resizes=0,reorders=0;
    PanelLayoutCallbacks callbacks;callbacks.changed=[&]{++selections;};callbacks.resized=[&]{++resizes;};callbacks.leaf=[&](const QString &id){return widgets.value(id);};
    callbacks.reordered=[&]{++reorders;};
    callbacks.title=[](const QString &id){return id=="program"?QString("Program Monitor"):id=="mixer"?QString("Mixer"):id;};
    auto root=buildPanelLayoutSurface(tree,&host,&host,callbacks);check(root!=nullptr,"shared surface builds existing widgets");
    if(root){layout->addWidget(root);root->show();host.show();QApplication::processEvents();
        const auto snapshot=panelLayoutSnapshot(root);QStringList retained;
        check(groupTreeNames(snapshot,retained)&&retained.size()==4,"snapshot retains every panel once");
        auto tabs=root->findChild<QTabWidget *>();check(tabs&&tabs->tabText(0)=="Program Monitor + Mixer","tabbed section uses actual composite title");
        if(tabs) {
            const auto point=tabs->tabBar()->mapToGlobal(tabs->tabBar()->rect().center());
            const auto hit=selectDockScope(widgets.values(),&host,point);
            check(hit.surface==tabs && hit.drop.placement!=DropPlacement::Tab,"a split section header offers no edge-adjacent tab target");
            const auto above=selectDockScope(widgets.values(),&host,tabs->tabBar()->mapToGlobal(QPoint(tabs->tabBar()->width()/2,1)));
            check(above.surface==tabs && above.drop.placement==DropPlacement::Above,"a nested section tab strip offers a split above the section");
        }
        const auto parent=widgets["source"]->parentWidget();const auto frame=host.geometry();
        auto splitter=qobject_cast<QSplitter *>(root);
        for(int i=0;i<120;++i)if(splitter)splitter->splitterMoved(300+i,1);
        check(resizes==120 && selections==0,"continuous divider notifications never run tab/header selection work");
        if(tabs)tabs->setCurrentIndex(1);
        check(selections==1 && resizes==120,"tab selection retains its distinct header synchronization notification");
        if(tabs) {
            const auto strip=tabs->tabBar();const auto point=strip->mapToGlobal(strip->rect().center());
            const auto hit=selectDockScope(widgets.values(),&host,point);
            check(hit.surface==widgets["source"] && hit.drop.placement!=DropPlacement::Tab,"visible tab strip resolves selected panel edges without a tab target");
            const auto above=selectDockScope(widgets.values(),&host,strip->mapToGlobal(QPoint(strip->width()/2,1)));
            check(above.surface==widgets["source"] && above.drop.placement==DropPlacement::Above,"a selected leaf can split above its tab strip outside the body bounds");
        }
        check(widgets["source"]->parentWidget()==parent&&host.geometry()==frame,"selecting a covered tab preserves ownership and host geometry");
        if(tabs) {
            check(tabs->isMovable(),"shared native and floating tab groups enable built-in tab reordering");
            const auto selected=tabs->currentWidget();const auto previousKey=dockSectionKey(tabs);
            const auto beforeMove=selections;
            tabs->tabBar()->moveTab(1,0);
            const auto reordered=panelLayoutSnapshot(root);
            check(tabs->widget(0)==selected && tabs->currentWidget()==selected,"tab reordering retains the actual selected content widget");
            check(reorders==1 && selections==beforeMove && resizes==120,"tab reordering reports persistence once without header synchronization or divider work");
            check(dockSectionKey(tabs)==groupSectionTarget(panelLayoutSnapshot(tabs)) && dockSectionKey(tabs)!=previousKey &&
                dockSectionKey(root)==groupSectionTarget(reordered),"reordering refreshes section targets through the containing layout");
            const auto savedTabs=reordered["children"].toArray()[0].toObject();
            check(savedTabs["children"].toArray()[0].toObject()==source && savedTabs["selected"]==0,
                "the existing workspace snapshot persists tab order and selected panel");
        }
    }
    if(root)OpenGateTest::layoutUpdateChecks(root,check);
    const QRect frame(100,120,800,600);
    const QList<QPoint> points{{101,350},{898,350},{500,121},{500,718}};
    const QList<DropPlacement> edges{DropPlacement::Left,DropPlacement::Right,DropPlacement::Above,DropPlacement::Below};
    for(int i=0;i<points.size();++i){const auto drop=selectPanelDrop(frame,points[i]);check(drop.placement==edges[i]&&frame.contains(drop.preview),"each edge preview describes placement within the destination");}
    check(selectPanelDrop(frame,QPoint(300,300)).placement==DropPlacement::None,"neutral release has no docking destination");
    const auto before=widgets["source"]->parentWidget();
    check(!buildPanelLayoutSurface(splitGroupTree(source,source,Qt::Horizontal),&host,&host,callbacks)&&widgets["source"]->parentWidget()==before,"duplicate leaf rejection does not reparent real content");
    NativeArrangementPlan plan;QJsonObject states;for(const auto &id:widgets.keys())states[id]=QJsonObject{{"hidden",false}};
    const QJsonObject saved{{"version",1},{"kind","managed"},{"page","edit"},{"tree",tree},{"panels",states}};
    QSet<QString> available;for(const auto &id:widgets.keys())available.insert(id);
    check(NativeArrangementPlan::parse(saved,"edit",available,plan).isEmpty(),"shared parser accepts the saved managed tree");
    const auto valid=plan.json();check(!NativeArrangementPlan::parse(saved,"color",available,plan).isEmpty()&&plan.json()==valid,"cross-page rejection preserves the previous valid plan");
    QJsonObject working=saved;working["layout_mode"]="managed";working["selected_arrangement"]="resolve-layout.edit";
    QJsonObject persisted;check(PageWorkspaceState::record(persisted,"edit",working).isEmpty(),"working state recorded independently of preset updates");
    QJsonObject native{{"page","edit"},{"layout_mode","native"}};PageWorkspaceState::record(persisted,"edit",native);
    check(PageWorkspaceState::managedView(persisted,"edit")["tree"]==tree,"Native transition preserves unsaved managed checkpoint");
    PanelPresentation presentation;check(presentation.move(PanelPlacement::FloatingSurface,"retained-host"),"explicit placement identifies retained host");
    presentation.visible=false;presentation.expanded=true;
    check(presentation.placement==PanelPlacement::FloatingSurface&&presentation.surface=="retained-host","visibility and temporary expansion preserve durable placement");
    std::printf("shared layout policy failures=%d\n",failures);return failures?1:0;
}
