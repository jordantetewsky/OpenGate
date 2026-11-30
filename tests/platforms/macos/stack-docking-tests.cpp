// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QVBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <cstdio>
#include "dockscopetargets.h"
#include "panellayoutsurface.h"
#include "panellayoutsnapshot.h"
#include "nativearrangement.h"
#include "panelgroup.h"
#include "../../core/workspace-callers/headerparentchanges.h"
int main(int argc,char **argv) {
 QApplication app(argc,argv);qputenv("UNBOUND_TEST_HIDDEN_HOSTS","1");int failures=0;
 auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
 using namespace Unbound;
 QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.resize(1000,800);auto layout=new QVBoxLayout(&host);
 QHash<QString,QWidget *> cells;for(const auto &id:{"source","program","timeline"}){auto w=new QWidget(&host);w->setProperty("groupPanel",id);w->setWindowTitle(id);w->setMinimumSize(100,100);cells[id]=w;}
 const auto column=splitGroupTree({{"panel","source"}},{{"panel","program"}},Qt::Vertical);
 const auto tree=splitGroupTree(column,{{"panel","timeline"}},Qt::Horizontal);
 PanelLayoutCallbacks callbacks;callbacks.leaf=[&](QString id){return cells.value(id);};callbacks.title=[](QString id){return id=="source"?QString("Source Monitor"):id=="program"?QString("Program Monitor"):id=="mixer"?QString("Mixer"):QString("Timeline");};
 auto root=buildPanelLayoutSurface(tree,&host,&host,callbacks);layout->addWidget(root);for(auto cell:cells)cell->show();root->show();host.show();app.processEvents();layout->activate();app.processEvents();
 const auto leaves=cells.values();auto source=cells["source"];auto stack=source->parentWidget();
 const QRect sf(source->mapToGlobal(QPoint()),source->size()),stackFrame(stack->mapToGlobal(QPoint()),stack->size()),outer(root->mapToGlobal(QPoint()),root->size());
 for(const auto &point:{QPoint(sf.left()+14,sf.top()+sf.height()/4),QPoint(sf.right()-14,sf.top()+sf.height()/4),QPoint(sf.center().x(),sf.top()+2),QPoint(sf.center().x(),sf.bottom()-2)}) {
  const auto hit=selectDockScope(leaves,&host,point);check(hit.surface==source&&hit.frame==sf,"each individual panel edge keeps its exact panel bounds");
 }
 const QList<QPoint> points{{stackFrame.left()+31,stackFrame.center().y()},{stackFrame.right()-31,stackFrame.center().y()},{stackFrame.center().x(),stackFrame.top()+31},{stackFrame.center().x(),stackFrame.bottom()-31}};
 const QList<DropPlacement> placements{DropPlacement::Left,DropPlacement::Right,DropPlacement::Above,DropPlacement::Below};
 for(int i=0;i<points.size();++i){const auto hit=selectDockScope(leaves,&host,points[i]);if(hit.surface!=stack)std::fprintf(stderr,"Stack hit diagnostic: edge=%d point=%d,%d stack=%d,%d %dx%d selected=%s section=%s\n",i,points[i].x(),points[i].y(),stackFrame.x(),stackFrame.y(),stackFrame.width(),stackFrame.height(),hit.surface?qPrintable(hit.surface->objectName()):"none",qPrintable(dockSectionKey(hit.surface)));check(hit.surface==stack&&hit.frame==stackFrame&&hit.drop.placement==placements[i],"each stack edge is reachable independently of its individual panels");check(stackFrame.contains(hit.drop.preview),"stack preview stays within the selected stack");}
 const auto full=selectDockScope(leaves,&host,QPoint(outer.left()+14,outer.center().y()));check(full.surface==root,"outer stack scope is independently reachable");
 int neutralPoints=0;for(int x=outer.left();x<qMin(outer.right(),outer.left()+80);++x)neutralPoints+=!selectDockScope(leaves,&host,QPoint(x,outer.center().y())).surface;
 check(neutralPoints>=4,"neutral space between nearby stack targets remains reachable on narrow layouts");
 // Nested vertical stacks must be reachable along either real side, not only
 // a small midpoint patch or an inset line hidden behind a leaf header.
 auto title=new QLabel("Program Monitor",cells["program"]);title->setGeometry(0,0,cells["program"]->width(),28);title->show();
 registerDockTitle(cells["program"],title);app.processEvents();
 for(int y:{stackFrame.top()+14,stackFrame.top()+stackFrame.height()/4,
            title->mapToGlobal(QPoint(0,14)).y(),stackFrame.bottom()-30}) {
  for(bool right:{false,true}) {
   const int x=right?stackFrame.right()-2:stackFrame.left()+2;
   for(bool nativeLeaves:{false,true}) {
   const auto hit=selectDockScope(leaves,&host,QPoint(x,y),nativeLeaves);
   check(hit.surface==stack && hit.drop.placement==(right?DropPlacement::Right:DropPlacement::Left),
         "continuous outer sides select the complete vertical stack, including across child titles");
   }
  }
 }
 for(auto cell:cells) {
  const auto frame=dockVisibleBounds(cell);const auto point=frame.center();
  const auto hit=selectDockScope(leaves,&host,point);
  const auto placement=hit.drop.placement==DropPlacement::None?selectPanelDrop(hit.frame,point).placement:hit.drop.placement;
  check(hit.surface==cell && placement==DropPlacement::Tab,"center tab targeting survives whole-stack side bands");
 }
 const auto key=groupSectionTarget(column);const QJsonObject added{{"panel","mixer"}};
 const auto besideStack=insertGroupTree(tree,added,key,Qt::Horizontal,true);
 const auto besidePanel=insertGroupTree(tree,added,"source",Qt::Horizontal,true);
 check(besideStack["children"].toArray()[0].toObject()["children"].toArray()[1].toObject()==column,"stack insertion preserves the complete vertical pair as one subtree");
 check(besidePanel["children"].toArray()[0].toObject()["children"].toArray()[1].toObject()==QJsonObject{{"panel","program"}},"individual insertion leaves the sibling panel in place");
 check(groupTreeHasTarget(tree,key)&&!groupTreeHasTarget(tree,groupSectionTarget(splitGroupTree(added,{{"panel","source"}},Qt::Vertical))),"stale or unrelated stack targets are rejected");
 check(!selectDockScope(leaves,&host,host.mapToGlobal(QPoint(-1,-1))).surface,"desktop space never becomes a stack target");
 check(panelLayoutTitle(column,callbacks.title)=="Source Monitor + Program Monitor","composite tab names use the actual panel names");
 check(panelLayoutTitle(splitGroupTree({{"panel","program"}},{{"panel","mixer"}},Qt::Horizontal),callbacks.title)=="Program Monitor + Mixer","reported Program/Mixer section uses actual panel names instead of Panel");
 auto tabTree=splitGroupTree(column,{{"panel","timeline"}},Qt::Orientation(0));
 auto tabs=buildPanelLayoutSurface(tabTree,&host,&host,callbacks);
 auto tabWidget=qobject_cast<QTabWidget *>(tabs);check(tabWidget&&tabWidget->tabText(0)=="Source Monitor + Program Monitor"&&tabWidget->tabText(1)=="Timeline","nested tab construction never calls a valid section Panel");
 // Native mounting uses the same subtree target and keeps exact native owners.
 QWidget main;main.setAttribute(Qt::WA_DontShowOnScreen);main.resize(1000,700);auto mainLayout=new QVBoxLayout(&main);auto page=new QWidget(&main);page->setObjectName("WStackPage_Conform");mainLayout->addWidget(page);auto original=new QHBoxLayout(page);
 QList<QWidget *> panes;for(const auto &id:{"source","program","mixer"}){auto pane=new QWidget(page);pane->setObjectName(id);auto body=new QVBoxLayout(pane);body->addWidget(new QLabel(id,pane));original->addWidget(pane);panes.append(pane);}main.show();app.processEvents();
 ManagedPanelSession a,b,c;check(a.undock(panes[0],page,"Source Monitor").isEmpty()&&b.undock(panes[1],page,"Program Monitor").isEmpty()&&c.undock(panes[2],page,"Mixer").isEmpty(),"native stack test acquires original panel content");
 NativeArrangement arrangement;check(arrangement.initialize(page,{{"source",&a},{"program",&b}},column).isEmpty(),"native stack mounts through the existing owner");
 check(arrangement.add({{"mixer",&c}},added,key,Qt::Horizontal,true).isEmpty(),"native stack accepts a whole-section split");
 check(arrangement.snapshot()["children"].toArray()[1].toObject()["orientation"]=="vertical","native section split preserves the original vertical stack");
 check(arrangement.restore(false)&&a.dock().isEmpty()&&b.dock().isEmpty()&&c.dock().isEmpty(),"native stack docking remains reversible");
 check(panes[0]->parentWidget()==page&&panes[1]->parentWidget()==page&&panes[2]->parentWidget()==page&&page->layout()==original,"Native return restores original owners and layout");
 check(a.undock(panes[0],page,"Source Monitor").isEmpty()&&b.undock(panes[1],page,"Program Monitor").isEmpty()&&c.undock(panes[2],page,"Mixer").isEmpty(),"floating stack reacquires the original panels");
 a.window()->setObjectName("unboundFloating_source");b.window()->setObjectName("unboundFloating_program");c.window()->setObjectName("unboundFloating_mixer");
 PanelGroup group(nullptr);check(group.join(&a,&b,Qt::Vertical).isEmpty(),"floating stack uses the existing group session");
 {
  const auto saved=group.snapshot();auto changed=saved;auto tree=changed["tree"].toObject();
  QPointer<QSplitter> retained=group.window()->findChild<QSplitter *>();
  const auto parent=panes[0]->parentWidget();
  tree["orientation"]="horizontal";tree["sizes"]=QJsonArray{3,2};changed["tree"]=tree;
  check(group.restore(changed) && retained && retained->orientation()==Qt::Horizontal && panes[0]->parentWidget()==parent,
        "floating axis and proportion restoration retains the container and content parents");
  if(retained){const auto sizes=retained->sizes();check(sizes.size()==2 && qAbs(sizes[0]*2-sizes[1]*3)<=10,
        "floating presentation update applies requested divider proportions");}
  check(group.restore(saved),"floating presentation restores original axis before section insertion");
 }
 {
  QWidget destination;destination.setAttribute(Qt::WA_DontShowOnScreen);destination.setObjectName("unboundFloating_edgeDestination");
  destination.setGeometry(100,100,600,450);destination.show();app.processEvents();
  const auto bounds=destination.frameGeometry();const auto saved=group.snapshot();
  const auto order=[&]{return QList<qint64>{nativeWindowNumber(&destination)};};
  const QList<QPoint> approach{{bounds.left()+20,bounds.center().y()},{bounds.right()-20,bounds.center().y()},bounds.center()};
  const QList<DropPlacement> expected{DropPlacement::Left,DropPlacement::Right,DropPlacement::Tab};
  for(int i=0;i<approach.size();++i){
   const auto hit=resolveDockDestination(group.window(),approach[i],{},order);
   check(hit.surface==&destination && hit.drop.placement==expected[i],"a combined floating group resolves both inside edges and the center tab target");
  }
  check(group.snapshot()==saved,"previewing destinations does not split or reparent the dragged group");
 }
 check(group.add(&c,Qt::Horizontal,true,key).isEmpty(),"floating stack accepts the same whole-section target");
 check(group.snapshot()["tree"].toObject()["children"].toArray()[1].toObject()["orientation"]=="vertical","floating section insertion preserves the vertical pair");
 group.dissolve(true);check(panes[0]->parentWidget()==page&&panes[1]->parentWidget()==page&&panes[2]->parentWidget()==page,"floating stack Native return restores original owners");
 const auto exerciseTabDirections=[&](QTabWidget *tabs){
  auto bar=tabs->tabBar();
  const auto send=[&](QEvent::Type type,QPoint global,Qt::MouseButton button,Qt::MouseButtons buttons){
   QMouseEvent event(type,QPointF(bar->mapFromGlobal(global)),QPointF(global),button,buttons,Qt::NoModifier);QApplication::sendEvent(bar,&event);
  };
  for(int from:{0,1,1,0}){
   tabs->setCurrentIndex(1-from);app.processEvents();
   auto moved=tabs->widget(from);const auto frame=tabs->geometry();
   const QPoint start=bar->mapToGlobal(bar->tabRect(from).center());
   const QPoint end=bar->mapToGlobal(bar->tabRect(1-from).center());
   send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);
   for(int step=1;step<=20;++step)send(QEvent::MouseMove,start+(end-start)*step/20,Qt::NoButton,Qt::LeftButton);
   send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);app.processEvents();
   check(tabs->widget(1-from)==moved && tabs->currentWidget()==moved,"either inactive tab can be grabbed and reordered in both directions");
   check(tabs->geometry()==frame,"grabbing the other tab preserves strip geometry");
  }
 };
 // Reordering uses the assembled owners and their existing persistence formats.
 const auto pair=splitGroupTree({{"panel","source"}},{{"panel","program"}},Qt::Orientation(0));
 check(a.undock(panes[0],page,"Source Monitor").isEmpty()&&b.undock(panes[1],page,"Program Monitor").isEmpty(),"tab persistence reacquires native panels");
 check(arrangement.initialize(page,{{"source",&a},{"program",&b}},pair).isEmpty(),"native tab owner initializes");
 int reorderedNotifications=0;arrangement.resized=[&]{++reorderedNotifications;};
 auto nativeTabs=page->findChild<QTabWidget *>();
 if(nativeTabs){
  exerciseTabDirections(nativeTabs);nativeTabs->setCurrentIndex(0);reorderedNotifications=0;
  {
   OpenGateTest::HeaderParentChanges headers(page);
   for(int i=0;i<3;++i)arrangement.setPanelVisible("source",true);
   check(headers.changes==0,"repeated native visibility requests retain unchanged header controls in place");
  }
  nativeTabs->tabBar()->moveTab(0,1);
  const auto saved=arrangement.savedPlan("edit");const auto ordered=arrangement.snapshot();
  QPointer<QTabWidget> retainedNative=nativeTabs;
  check(arrangement.restorePresentation(saved).isEmpty() && retainedNative && page->findChild<QTabWidget *>()==retainedNative,
        "restoring an unchanged native presentation retains its existing tab widgets");
  check(reorderedNotifications==1 && arrangement.selected("source"),"native reorder schedules existing persistence and retains selected content");
  nativeTabs->tabBar()->moveTab(1,0);
  check(arrangement.restorePresentation(saved).isEmpty() && arrangement.snapshot()==ordered && arrangement.selected("source"),"native saved presentation restores reordered tabs and selection");
 }else check(false,"native owner exposes its real tab strip");
 arrangement.resized={};check(arrangement.restore(true),"native reordered tabs return their original owners");
 check(a.undock(panes[0],page,"Source Monitor").isEmpty()&&b.undock(panes[1],page,"Program Monitor").isEmpty(),"floating tabs reacquire native panels");
 check(group.join(&a,&b,Qt::Orientation(0)).isEmpty(),"floating tab owner initializes");
 auto floatingTabs=group.window()->findChild<QTabWidget *>();
 if(floatingTabs){
  exerciseTabDirections(floatingTabs);
  const auto selected=floatingTabs->currentWidget();floatingTabs->tabBar()->moveTab(0,1);
  const auto saved=group.snapshot();const auto ordered=saved["tree"].toObject();
  QPointer<QTabWidget> retainedFloating=floatingTabs;
  check(group.restore(saved) && retainedFloating && group.window()->findChild<QTabWidget *>()==retainedFloating,
        "restoring an unchanged floating presentation retains its existing tab widgets");
  check(floatingTabs->currentWidget()==selected,"floating reorder retains selected content without rebuilding");
  floatingTabs->tabBar()->moveTab(1,0);
  check(group.restore(saved) && group.snapshot()["tree"].toObject()==ordered,"floating saved presentation restores reordered tabs and selection");
 }else check(false,"floating owner exposes its real tab strip");
 group.dissolve(true);check(panes[0]->parentWidget()==page&&panes[1]->parentWidget()==page,"reordered floating tabs return their original owners");
 if(!failures)std::puts("PASS: individual/all stack edges, nested section insertion, accurate titles, stale-target rejection and native ownership recovery");return failures?1:0;
}
