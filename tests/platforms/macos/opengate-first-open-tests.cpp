#include "../../core/workspace-callers/fixtureevidence.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QMenuBar>
#include <QProcess>
#include <QInputDialog>
#include <QListWidget>
#include <QTemporaryDir>
#include <QThread>
#include <cstdio>
#include "panelcontrols.h"
#include "../workspacetestactivation.h"
#ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
#include "../windows/windowing/managedbootstrap.h"
#endif
static void settle(int ms=600){
 QElapsedTimer t;
 t.start();
 while(t.elapsed()<ms){QApplication::processEvents();QThread::msleep(1);}
 // A manually pumped event loop does not drain Qt's deferred deletion queue.
 QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
}
template<class T>T *component(QObject *owner){for(auto child:owner->children())if(auto v=dynamic_cast<T *>(child))return v;return nullptr;}
#include "../../core/workspace-callers/retainedclosechecks.h"
#include "../../core/workspace-callers/persistencesnapshots.h"
#include "../../core/workspace-callers/nativenavigationchecks.h"
#include "../../core/workspace-callers/nativepresetfixture.h"
#include "../../core/workspace-callers/mixerpanelchecks.h"
#include "../../core/workspace-callers/sectionheaderchecks.h"
int main(int argc,char **argv){
 QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);QTemporaryDir files(OpenGateTest::evidenceTemplate("opengate-first-open-tests"));OpenGateTest::retainEvidence(files);
 const bool restart=app.arguments().contains("--restart-check");
 if(!restart){qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());qputenv("UNBOUND_WORKSPACE_FILE",(files.path()+"/Workspace.json").toUtf8());qputenv("UNBOUND_ARRANGEMENTS_FILE",(files.path()+"/Arrangements.json").toUtf8());}qputenv("UNBOUND_TEST_HIDDEN_HOSTS","1");
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_SOURCE_RECALL") && !restart) {
  const auto directory=files.path()+"/presets";QDir().mkpath(directory);qputenv("OPENGATE_PRESET_DIRECTORY",directory.toUtf8());
  QSaveFile config(directory+"/config.user.xml");config.open(QIODevice::WriteOnly);
  config.write("<Config><CustomKeyboardPreset>Active</CustomKeyboardPreset></Config>");config.commit();
  QSaveFile presetFile(directory+"/keyboard.preset.xml");presetFile.open(QIODevice::WriteOnly);
  presetFile.write(nativePresetFixture({{"clipFindClipInMediaPool",{QKeySequence("Alt+G")}},
    {"timelineFindCurrentTimelineInMediaPool",{QKeySequence("Alt+H")}},
    {"FusionWidget.fixture",{QKeySequence("Alt+G")}}, {"unrelatedEditCommand",{QKeySequence("R")}}}));presetFile.commit();
 }
 int failures=0;auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
 const bool displayed=qEnvironmentVariableIntValue("OPENGATE_TEST_DISPLAYED_MIXER");
 if(displayed)qputenv("UNBOUND_TEST_HIDDEN_HOSTS","0");
 QWidget main;if(!displayed)main.setAttribute(Qt::WA_DontShowOnScreen);main.setObjectName("UiMainWindow");main.resize(1400,900);auto outer=new QVBoxLayout(&main);
 auto bar=new QMenuBar(&main);bar->setNativeMenuBar(false);outer->setMenuBar(bar);auto workspace=bar->addMenu("Workspace");workspace->setObjectName("workspace");
 auto toolbar=new QStackedWidget(&main);auto tools=new QWidget;tools->setObjectName("pageSingleScreenModeTools");toolbar->addWidget(tools);outer->addWidget(toolbar);auto toolrow=new QHBoxLayout(tools);auto left=new QWidget(tools);left->setObjectName("frameEditTopBarLeftSSM");toolrow->addWidget(left);auto leftrow=new QHBoxLayout(left);leftrow->addWidget(new QPushButton("Media Pool",left));auto right=new QWidget(tools);right->setObjectName("frameEditTopBarRightSSM");right->setLayout(new QHBoxLayout);toolrow->addWidget(right);
 auto pageStack=new QStackedWidget(&main);outer->addWidget(pageStack,1);auto page=new QWidget(pageStack);page->setObjectName("WStackPage_Conform");pageStack->addWidget(page);auto fusion=new QWidget(pageStack);fusion->setObjectName("WStackPage_Fusion");pageStack->addWidget(fusion);auto color=new QWidget(pageStack);color->setObjectName("WStackPage_Color");pageStack->addWidget(color);auto native=new QHBoxLayout(page);
 QHash<QString,QWidget *> nativePanels;for(const auto &id:{"frameConformTimelines","widgetEditSourcePlayer","widgetEditTimelinePlayer","frameEditPageMediaPool","frameEditPageEditIndex","widgetEditInspector","frameEditPageMetadata"}){
  auto panel=new QWidget(page);panel->setObjectName(id);auto layout=new QVBoxLayout(panel);layout->addWidget(new QPushButton(id,panel));native->addWidget(panel);nativePanels[id]=panel;if(QString(id)=="frameEditPageMetadata")panel->hide();
 }
 #ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_WINDOWS_OUTER_INSPECTOR"))nativePanels["widgetEditInspector"]->setObjectName("frameEditPageInspector");
 #endif
 auto clips=new QListWidget;clips->setObjectName("mediaPoolClipView");clips->addItems({"Clip A","Clip B"});nativePanels["frameEditPageMediaPool"]->layout()->addWidget(clips);
 auto mixer=new QWidget(nativePanels["frameConformTimelines"]);mixer->setObjectName("frameEditAudioMeter");
 auto mixerLayout=new QVBoxLayout(mixer);auto mixerRow=new QWidget(mixer);mixerRow->setObjectName("frameMixerMeterTitle");auto mixerTools=new QHBoxLayout(mixerRow);
 // Resolve can paint an elided title without storing it in QLabel::text().
 auto mixerTitle=new QLabel(QString(),mixerRow);mixerTitle->setObjectName("lblMixerMeter");mixerTitle->setMinimumSize(70,24);mixerTools->addWidget(mixerTitle);auto mixerOptions=new QToolButton(mixerRow);mixerOptions->setObjectName("btnAudioMixerOptions");mixerTools->addWidget(mixerOptions);mixerLayout->addWidget(mixerRow);
 auto mixerContent=new QWidget(mixer);mixerContent->setObjectName("frameEditAudioMixer");mixerContent->setMaximumWidth(864);
 auto tracks=new QHBoxLayout(mixerContent);auto nativeFader=new QPushButton("Native fader",mixerContent);nativeFader->setMaximumWidth(70);tracks->addWidget(nativeFader);mixerLayout->addWidget(mixerContent);
 int nativeMixerClicks=0;QObject::connect(nativeFader,&QPushButton::clicked,mixerContent,[&]{++nativeMixerClicks;});
 nativePanels["frameConformTimelines"]->layout()->addWidget(mixer);
 class PageButton : public QPushButton {
 public:
  using QPushButton::QPushButton;
  void paintEvent(QPaintEvent *) override {
   QPainter p(this);
   if(!p.isActive()) return;
   p.fillRect(rect(),Qt::black);
   p.fillRect(width()/2-8,6,16,6,Qt::cyan);
   p.fillRect(0,height()-2,width(),2,Qt::red);
  }
 };
 auto footer=new QWidget(&main);footer->setObjectName("m_PageSwitcherContainer");outer->addWidget(footer);auto footrow=new QHBoxLayout(footer);for(const auto &id:{"buttonConformPanel","buttonFusionPanel","buttonHome","buttonConfig"}){auto b=QString(id)=="buttonConformPanel" ? new PageButton(id,footer) : new QPushButton(id,footer);b->setObjectName(id);footrow->addWidget(b);}
 auto showPage=workspace->addMenu("Show Page");
 showPage->setObjectName("workspaceShowPage");
 auto *showPageLink=showPage->menuAction();
 auto switchPage=workspace->addMenu("Switch to Page");
 switchPage->addAction("Edit");
 switchPage->addAction("Fusion");
 auto showEdit=showPage->addAction("Edit");
 showEdit->setObjectName("workspaceShowPageEdit");
 showEdit->setCheckable(true);
 // Resolve starts with the native defaults even after a hidden page was saved.
 showEdit->setChecked(true);
 showPage->addAction("Fusion");
 auto edit=footer->findChild<QPushButton *>("buttonConformPanel");
 edit->setCheckable(true);
 QObject::connect(edit,&QPushButton::clicked,pageStack,[&]{pageStack->setCurrentWidget(page);});
 auto navigation=workspace->addAction("Show Page Navigation");navigation->setCheckable(true);navigation->setChecked(true);QObject::connect(navigation,&QAction::toggled,footer,&QWidget::setVisible);
 // Native Index can be visible only during its selector activation, then
 // hidden by Resolve's next queued visibility update while its slot is leased.
 auto index=nativePanels["frameEditPageEditIndex"];index->hide();
 auto indexToggle=new QPushButton("Index",left);indexToggle->setObjectName("btnEditToggleEditIndexInSSM");indexToggle->setCheckable(true);leftrow->addWidget(indexToggle);
 int indexActivations=0;
 QObject::connect(indexToggle,&QPushButton::clicked,page,[&](bool checked){
  ++indexActivations;if(!checked){index->hide();return;}
  auto reveal=[index,page]{index->show();QTimer::singleShot(0,page,[index]{if(index->layout())index->hide();});};
  if(qEnvironmentVariableIntValue("OPENGATE_TEST_DELAYED_INDEX"))QTimer::singleShot(1500,page,reveal);else reveal();
 });
 // Resolve's toolbar lives inside the page tree that gets parked, not as a
 // sibling supplied by our fixture. Keep that ownership topology realistic.
 outer->removeWidget(toolbar);native->insertWidget(0,toolbar);
 main.show();settle();
 QWidget projectStrip(&main);projectStrip.setObjectName("UiProjectsMainBarImp");
 projectStrip.setGeometry(0,page->mapTo(&main,QPoint()).y(),100,32);projectStrip.show();
 if(restart && qEnvironmentVariableIntValue("OPENGATE_TEST_PAIRED_EDIT")) {
    auto *project=new QPushButton("Active project",&projectStrip);
    project->setObjectName("btnProjectsMainBarProjectList");
    project->show();
    auto *cut=new QWidget(pageStack);
    cut->setObjectName("WStackPage_FirstCut");
    pageStack->addWidget(cut);
    pageStack->setCurrentWidget(cut);
 }
 {
#ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
 ManagedBootstrapFixture bootstrap(app.arguments().last());
 check(bootstrap.controller()!=nullptr,qPrintable(bootstrap.error));
 if(!bootstrap.controller())return 1;
 auto &controls=*bootstrap.controller();
#else
 auto deviceProfiles=std::make_shared<Unbound::SpeedEditorProfiles>(files.filePath("SpeedEditor.json"));
 PanelControls controls(Unbound::NativeKeyboardEditor::create,deviceProfiles);
#endif
 settle(qEnvironmentVariableIntValue("OPENGATE_TEST_DELAYED_INDEX")?4500:2500);const auto frame=main.geometry();auto binding=component<Unbound::NativeWorkspaceBinding>(&controls);auto menu=bar->findChild<QMenu *>("unboundWorkspaceUI");
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_RETAINED_CLOSE")) {
  checkRetainedClose(controls,main,*pageStack,page,fusion,check);
  std::printf("retained close failures=%d\n",failures);return failures?1:0;
 }
 recordPersistenceSnapshot(restart?"restart":"first-open");
 if(restart && qEnvironmentVariableIntValue("OPENGATE_TEST_PAIRED_EDIT")) {
  auto key=footer->findChild<QAbstractButton *>("openGatePage_edit");
  auto toggle=showPage->findChild<QAction *>("openGateShowEditPage");
  check(pageStack->currentWidget()==page && key && key->isChecked() && key->isHidden() &&
        toggle && !toggle->isChecked() && binding->active() &&
        edit->isHidden() && !showEdit->isChecked(),
        "fresh process applies the restored native Edit choice and saved OpenGate choice independently");
  return failures?1:0;
 }
 if(restart){
  check(binding&&binding->active()&&!binding->contains("frameEditPageMediaPool"),"restart retains the unsaved detached panel instead of reloading Resolve Layout");
  auto header=component<Unbound::PinnedWorkspaceHeader>(&controls);check(header&&!header->shown(),"restart retains the unsaved hidden header");
  return failures?1:0;
 }
 check(binding&&binding->active(),"first open mounts existing panel tree in the primary workspace");
 {
  auto stash=main.findChild<QWidget *>("unboundNativeLayoutStash");
  check(stash&&stash->isVisible()&&!stash->mask().intersects(stash->rect()),"assembled full workspace preserves clipped native visibility without launch flags");
 }
 check(indexActivations==1,"startup acquires native Index once without a repeated toggle loop");
 if(!binding||!binding->active()){files.setAutoRemove(false);std::fprintf(stderr,"Startup logs retained: %s\n",qPrintable(files.path()));return 1;}

 check(!controls.isVisible(),"first open requires no Panel Manager");
 {
  auto workspaces=component<Unbound::WorkspaceArrangements>(&controls);
  QPointer<QWidget> owner=main.findChild<QWidget *>("unboundNativeArrangement");
  QPointer<QWidget> timeline=main.findChild<QWidget *>("unboundGroupCell_frameConformTimelines");
  QElapsedTimer clock;
  clock.start();
  if(workspaces&&workspaces->invoke)workspaces->invoke("Restore","opengate.resolve-layout.edit");
  const auto dispatchMs=clock.nsecsElapsed()/1000000.;
  settle(250);
  check(owner&&timeline&&binding->active()&&main.findChild<QWidget *>("unboundNativeArrangement")==owner&&
        main.findChild<QWidget *>("unboundGroupCell_frameConformTimelines")==timeline,
        "reloading the built-in layout retains the live workspace and timeline cell");
  std::printf("Repeated Resolve Layout dispatch %.3f ms\n",dispatchMs);
 }
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_PAIRED_EDIT")) {
  auto key=footer->findChild<QAbstractButton *>("openGatePage_edit");
  auto toggle=showPage->findChild<QAction *>("openGateShowEditPage");
  check(key && key->isChecked() && footrow->indexOf(key)==footrow->indexOf(edit)+1 &&
        toggle && toggle->isChecked() && showPage->actions().value(1)==toggle,
        "first launch selects the key next to Edit and exposes Show Page");
  check(toggle && toggle->text()=="Edit OpenGate","the native visibility row names the OpenGate Edit page");
  if(!key || !toggle)return 1;
  const auto underline=[&](QWidget *button) {
   const auto frame=footer->grab().toImage();
   const auto point=button->mapTo(footer,QPoint(button->width()/2,button->height()-1));
   const auto pixel=frame.pixelColor(point*frame.devicePixelRatio());
   return pixel.red()>180 && pixel.green()<100;
  };
  check(underline(key) && !underline(edit),"only the key is lit even with native page-index painting");
  toggle->trigger();settle();
  check(key->isHidden() && binding->active(),"hiding the key preserves the working layout");
  toggle->trigger();settle();
  showEdit->trigger();settle();
  check(edit->isHidden() && key->isVisible() && key->isChecked(),"OpenGate can be the only Edit button");
  edit->show();
  settle();
  check(edit->isHidden() && key->isVisible(),"a native refresh does not revive a hidden Edit symbol");
  toggle->trigger();settle();
  check(edit->isHidden() && key->isHidden() && binding->active(),"both Edit symbols can be hidden without leaving the workspace");
  showEdit->trigger();settle();
  check(edit->isVisible() && key->isHidden() && binding->active(),"restoring Edit alone preserves the hidden key");
  navigation->trigger();settle();
  check(!footer->isVisible() && showEdit->isChecked() && !toggle->isChecked(),"hiding the bar preserves individual page choices");
  navigation->trigger();settle();
  check(footer->isVisible() && edit->isVisible() && key->isHidden(),"showing the bar restores the chosen buttons");
  toggle->trigger();settle();
  check(edit->isVisible() && key->isVisible() && binding->active(),"both buttons can be restored independently");
  QPointer<QWidget> sharedMonitor;
  QRect managedFrame,nativeFrame;
  const auto monitorDoor=[&]{return main.findChild<QToolButton *>("openGateToolbarDoor_openGateGestureMonitor");};
  const bool monitorEnabled=qEnvironmentVariableIntValue("OPENGATE_EXPERIMENTAL_INPUT_CUSTOMIZATION")==1;
  if (monitorEnabled && monitorDoor()) {
   monitorDoor()->click();
   settle(450);
   for (auto *widget:QApplication::allWidgets())
    if (widget->objectName()=="openGateGestureMonitor") sharedMonitor=widget;
   check(sharedMonitor && sharedMonitor->isVisible(),"OpenGate monitor opens through the existing toolbar");
   if (sharedMonitor) {
    sharedMonitor->window()->move(220,220);
    settle(400);
    managedFrame=sharedMonitor->window()->geometry();
   }
  }
  auto pool=controls.findChild<QPushButton *>("undock_frameEditPageMediaPool");
  if (pool) pool->click();
  settle(500);
  check(pool && !binding->contains("frameEditPageMediaPool"),"unsaved pool change before switching");
  edit->click();settle(800);
  check(underline(edit) && !underline(key),"only the native Edit underline remains on return");
  auto source=nativePanels["widgetEditSourcePlayer"],program=nativePanels["widgetEditTimelinePlayer"];
  check(!binding->active() && !key->isChecked() && edit->isChecked() &&
        source->parentWidget()==page && program->parentWidget()==page &&
        (!main.findChild<QWidget *>("unboundTimelineUndock") ||
         main.findChild<QWidget *>("unboundTimelineUndock")->isHidden()),"native Edit returns both original viewers and removes managed chrome");
  auto door=main.findChild<QWidget *>("openGateToolbarDoors");
  check(!door || !door->findChild<QToolButton *>("openGateToolbarDoor_widgetEditSourcePlayer"),
        "native toolbar has no managed viewer controls");
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
  if(qEnvironmentVariableIntValue("OPENGATE_EXPERIMENTAL_INPUT_CUSTOMIZATION")) {
   auto monitorButton=monitorDoor();
   check(monitorButton && monitorButton->isVisible(),"Original UI retains the top Gesture Monitor button");
   const auto beforeMonitor=pageStack->geometry();
   if(monitorButton) monitorButton->click();
   settle(350);
   QWidget *monitor=nullptr;
   for (auto *widget:QApplication::allWidgets())
    if (widget->objectName()=="openGateGestureMonitor") {
     check(!monitor,"only one monitor exists across the destinations");
     monitor=widget;
    }
   check(monitor && monitor->isVisible() && monitor->window()!=&main && pageStack->geometry()==beforeMonitor,
         "native monitor floats over the untouched layout");
   auto pin=monitor ? monitor->window()->findChild<QToolButton *>("unboundPinWindow") : nullptr;
   check(pin,"native monitor keeps the pin control");
   if(pin)pin->click();
   settle(350);
   if(monitorButton) monitorButton->click();
   settle(350);
   check(monitor && !monitor->isVisible() && pageStack->geometry()==beforeMonitor,
         "monitor closes and returns its full area to the native page");
   if(monitorButton) monitorButton->click();
   settle(400);
   check(monitor && monitor->isVisible() && monitor->window()->property("unboundPinned").toBool(),
         "native monitor reopens with its pin");
   if (monitor) {
    check(monitor==sharedMonitor,"both pages reuse one content widget");
    monitor->window()->move(480,350);
    settle(450);
    nativeFrame=monitor->window()->geometry();
    check(nativeFrame!=managedFrame,"each page has a distinct monitor placement");
   }
   auto profile=nativePanels["frameConformTimelines"]->findChild<QWidget *>("openGateTimelineProfiles");
   check(profile && profile->isVisible(),"native timeline retains profile dropdowns");
   if (profile) {
    profile->setFixedWidth(620);
    settle();
    for(int i=0;i<3;++i) {
     auto button=profile->findChild<QToolButton *>("openGateTimelineProfile"+QString::number(i));
     check(button && button->isVisible() && button->menu(),"each profile opens a dedicated menu");
    }
#ifndef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
    auto *speed=profile->findChild<QToolButton *>("openGateTimelineProfile1");
    if(speed && speed->menu()) {
     check(deviceProfiles->create("Timeline test").isEmpty() &&
           deviceProfiles->assign("in","press",{{"command","markOut"}}).isEmpty() &&
           deviceProfiles->save().isEmpty(),"save a Speed Editor mapping for the timeline switcher");
     const auto custom=deviceProfiles->activeId();
     check(deviceProfiles->select(Unbound::SpeedEditorProfile::nativeId()).isEmpty(),"start with native dial profile");
     const auto use=[&](const QString &name) {
      auto *menu=speed->menu();
      QMetaObject::invokeMethod(menu,"aboutToShow");
      for(auto *action:menu->actions())if(action->text()==name){action->trigger();return true;}
      return false;
     };
     check(use("Timeline test") && deviceProfiles->committedProfile()["id"]==custom &&
           speed->toolTip().contains("Timeline test"),"timeline selects the saved profile and updates its label");
     check(use(Unbound::SpeedEditorProfile::nativeName()) &&
           deviceProfiles->committedProfile()==Unbound::SpeedEditorProfile::native(),
           "timeline restores the native profile");
    }
#endif
    profile->setFixedWidth(200);
    settle();
    int visible=0;
    for(auto button:profile->findChildren<QToolButton *>()) if(button->isVisible())++visible;
    check(visible==1,"narrow timeline uses the existing Profiles overflow");
    profile->setMinimumWidth(0);
    profile->setMaximumWidth(QWIDGETSIZE_MAX);
   }
  }
#endif
  const auto checkButtons=[&](QWidget *row) {
   QList<QRect> bounds;
   for(auto *button:row->findChildren<QAbstractButton *>()) {
    if (!button->isVisibleTo(row)) continue;
    const QRect rect(button->mapTo(row,QPoint()),button->size());
    check(!rect.isEmpty() && row->rect().contains(rect),"native buttons fit inside their row");
    for (const auto &other:bounds) check(!other.intersects(rect),"native button hit boxes are disjoint");
    bounds.append(rect);
   }
  };
  for (int width:{1400,1120,900}) {
   main.resize(width,900);
   settle(180);
   checkButtons(tools);
   checkButtons(footer);
#if defined(Q_OS_MAC) && defined(UNBOUND_NATIVE_TESTS)
   check(Unbound::nativeHeaderMenuFrameForTest(&main).isEmpty(),"Original UI releases the Panels title-bar button");
#endif
  }
  main.resize(1400,900);
  settle();
  auto detach=controls.findChild<QPushButton *>("undock_widgetEditSourcePlayer");
  if(detach)detach->click();
  settle();
  check(detach && !detach->isEnabled() && source->parentWidget()==page,"native Edit rejects managed placement");
  projectStrip.setGeometry(0,page->mapTo(&main,QPoint()).y(),100,35);
  for (auto *panel : {nativePanels["frameConformTimelines"], nativePanels["widgetEditInspector"], mixer,
                      nativePanels["widgetEditTimelinePlayer"]}) {
   auto *owner=panel->parentWidget();
   auto *expand=controls.findChild<QPushButton *>("expand_"+panel->objectName());
   check(expand && owner,"Native Edit supplies an expansion target");
   if(!expand || !owner)continue;
   const auto oldFrame=main.geometry();
   expand->click();settle(180);
   check(panel->window()==&main && panel->isVisible() && main.geometry()==oldFrame &&
         panel->size()==Unbound::workspaceViewportBounds(&main,page).size() &&
         !binding->active(),"Native Edit expands the original panel within the main window");
   auto *expanded=main.findChild<QWidget *>("openGateExpandedPanel");
   check(expanded && expanded->mapToGlobal(QPoint()).y()>=projectStrip.mapToGlobal({0,projectStrip.height()}).y(),
         "Native maximize clears the project title even when the page starts behind it");
   if(panel==mixer)
    check(mixerContent->maximumWidth()==QWIDGETSIZE_MAX,"native Mixer releases its width cap during expansion");
   main.resize(1200,800);settle(180);
   check(panel->size()==Unbound::workspaceViewportBounds(&main,page).size(),
         "native expansion follows the resized Edit viewport");
   main.resize(oldFrame.size());settle(180);
   QApplication::setActiveWindow(&main);
   check(controls.invokeWorkflowCommand("panel.expand.hovered"),"hovered maximize command restores the native panel");
   settle(180);
   check(panel->parentWidget()==owner && panel->window()==&main && panel->isVisible() &&
         mixerContent->maximumWidth()==864,"original native slot, visibility and Mixer cap restored");
  }
  auto destination=switchPage->findChild<QAction *>("openGateSwitchToPage");
  check(destination && switchPage->actions().value(1)==destination,"OpenGate sits beside Edit in Switch to Page");
  QMenu separate;
  auto *link=workspace->insertMenu(showPageLink,&separate);
  link->setText("&Show Page");
  workspace->removeAction(showPageLink);
  separate.addAction("&Edit")->setCheckable(true);
  separate.addAction("Fusion");
  settle();
  auto *late=separate.findChild<QAction *>("openGateShowEditPage");
  check(late && separate.actions().value(1)==late && late->isChecked(),"late submenu linked by parent action");
  separate.clear();
  auto *rebuiltEdit=separate.addAction("Montage");
  rebuiltEdit->setObjectName("workspaceShowPageEdit");
  rebuiltEdit->setCheckable(true);
  rebuiltEdit->setChecked(true);
  separate.addAction("Fusion");
  QMetaObject::invokeMethod(&separate,"aboutToShow");
  check(separate.actions().size()==3 && separate.actions()[1]->objectName()=="openGateShowEditPage",
        "a rebuilt submenu restores one checkbox before display");
  rebuiltEdit->trigger();settle();
  check(edit->isHidden() && key->isVisible(),"the native Edit action ID controls visibility after a menu rebuild");
  workspace->removeAction(link);
  workspace->addAction(showPageLink);
  settle();
  toggle=showPage->findChild<QAction *>("openGateShowEditPage");
  check(toggle && showPage->actions().value(1)==toggle,"restored menu has the current visibility action");
  check(!showEdit->isChecked() && edit->isHidden(),"the original menu reflects the choice made in its replacement");
  if(!toggle)return 1;
  toggle->trigger();
  if(destination)destination->trigger();
  settle(1600);
  check(key->isHidden() && binding->active(),"Switch to Page restores OpenGate with the key hidden");
  toggle->trigger();
  settle();
  check(binding->active() && key->isChecked() && !edit->isChecked() &&
        binding->contains("widgetEditSourcePlayer") && binding->contains("widgetEditTimelinePlayer") &&
        !binding->contains("frameEditPageMediaPool"),"key resumes unsaved workspace and managed viewers");
  if (monitorEnabled && sharedMonitor) {
   check(sharedMonitor->isVisible() && sharedMonitor->window()->geometry()==managedFrame &&
         !sharedMonitor->window()->property("unboundPinned").toBool(),
         "OpenGate restores its own monitor position and pin");
  }
  edit->click();settle(800);
  if(monitorEnabled) {
   auto *door=main.findChild<QToolButton *>("openGateToolbarDoor_openGateGestureMonitor");
   check(door && door->isChecked(),"return to Original Edit restores its own monitor visibility");
   Unbound::WorkspaceSettings persisted;
   const auto saved=Unbound::PageWorkspaceState::nativeGestureMonitor(persisted.data);
   check(saved["pinned"].toBool() && Unbound::WorkspaceSettings::rectangle(saved)==nativeFrame,
         "native checkpoint preserves the saved monitor rectangle and pin");
   int visible=0;
   for (auto *widget:QApplication::allWidgets()) if (widget->objectName()=="openGateGestureMonitor" && widget->isVisible()) {
    ++visible;
    if (widget->window()->geometry()!=nativeFrame || !widget->window()->property("unboundPinned").toBool())
     std::fprintf(stderr,"Native monitor wanted %d,%d %dx%d pinned, got %d,%d %dx%d pin=%d\n",
                  nativeFrame.x(),nativeFrame.y(),nativeFrame.width(),nativeFrame.height(),
                  widget->window()->x(),widget->window()->y(),widget->window()->width(),widget->window()->height(),
                  widget->window()->property("unboundPinned").toBool());
    check(widget==sharedMonitor && widget->window()->geometry()==nativeFrame &&
          widget->window()->property("unboundPinned").toBool(),"native position and pin survive the OpenGate round trip");
   }
   check(visible==1,"return to native has exactly one monitor");
  }
  pageStack->setCurrentWidget(fusion);settle(300);
  check(!sharedMonitor || !sharedMonitor->isVisible(),"monitor does not leak onto a different Resolve page");
  check(!key->isChecked() && !underline(key),"the key is inactive on Fusion");
  bool sawHandoff=false, doubleLit=false;
  const auto handoff=QObject::connect(edit,&QPushButton::clicked,key,[&]{
   sawHandoff=true;
   doubleLit=underline(key) && underline(edit);
  });
  key->click();
  check(sawHandoff && !doubleLit && underline(key) && !underline(edit),
        "only OpenGate is lit during the native Edit click and the pending workspace switch");
  QObject::disconnect(handoff);
  settle(1800);
  check(page->isVisible() && binding->active() && key->isChecked(),"key enters Edit from another page");
  toggle->trigger();settle();
  if(showEdit->isChecked()){showEdit->trigger();settle();}
  check(edit->isHidden() && key->isHidden() && binding->active(),"both hidden before restart");
  auto *project=new QPushButton("Active project",&projectStrip);
  project->setObjectName("btnProjectsMainBarProjectList");
  project->show();
  settle();
  QFile destinationFile(files.filePath("LastWorkspacePage.json"));
  check(destinationFile.open(QIODevice::ReadOnly) &&
        QJsonDocument::fromJson(destinationFile.readAll()).object()["page"]=="edit",
        "save the working Edit destination before a native Cut startup");
  QProcess child;
  child.setProgram(app.applicationFilePath());
  child.setArguments({"--restart-check"});
  child.start();
  check(child.waitForFinished(30000),"fresh process checks page navigation choice");
  std::fprintf(stderr,"%s",child.readAllStandardError().constData());
  check(child.exitStatus()==QProcess::NormalExit && child.exitCode()==0,"page visibility survives restart");
  return failures?1:0;
 }
 #ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
 for(int requestIndex=0;requestIndex<2;++requestIndex) {
  QSaveFile request(Unbound::diagnosticDirectory()+"/show-controls.request");
  check(request.open(QIODevice::WriteOnly),"production workflow launch request opens");request.write(QByteArray::number(requestIndex));
  check(request.commit(),"production workflow launch request publishes atomically");settle(250);
  check(controls.isVisible(),"production DLL consumes workflow entry and shows its retained manager");
  check(!QFile::exists(request.fileName()),"production workflow entry is single-use");
  int managers=0;for(auto window:QApplication::topLevelWidgets())if(window->objectName()=="unboundPanelTest")++managers;
  check(managers==1,"repeated workflow entry never creates another controller");controls.hide();
 }
 #endif
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_STACK_DROP")) {
  auto poolPlacement=controls.findChild<QPushButton *>("undock_frameEditPageMediaPool");if(poolPlacement)poolPlacement->click();settle(350);
  Unbound::WorkspaceFloatingHost *floatingPool=nullptr;for(auto window:QApplication::topLevelWidgets())if(window->objectName()=="unboundFloating_frameEditPageMediaPool")floatingPool=dynamic_cast<Unbound::WorkspaceFloatingHost *>(window);
  auto sourceCell=main.findChild<QWidget *>("unboundGroupCell_widgetEditSourcePlayer");QWidget *column=nullptr;
  for(auto ancestor=sourceCell?sourceCell->parentWidget():nullptr;ancestor&&ancestor!=&main;ancestor=ancestor->parentWidget())
   if(auto splitter=qobject_cast<QSplitter *>(ancestor))if(splitter->orientation()==Qt::Vertical&&!Unbound::dockSectionKey(splitter).isEmpty()){column=splitter;break;}
  check(floatingPool&&column,"assembled docking flow finds a floating panel and the retained vertical stack");
  if(floatingPool&&column) {
   const auto key=Unbound::dockSectionKey(column);const QRect frame(column->mapToGlobal(QPoint()),column->size());Unbound::DockScopeHit hit;QPoint pointer;int reachable=0;
   auto leaves=Unbound::nativeDockSurfaces(&main);
#ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
   // Inline static registries are private to each Windows DLL/EXE. Discover the
   // actual rendered cells for the geometry assertion; exercise the DLL's own
   // registry through its event filter below, never an empty EXE-local copy.
   leaves.clear();for(auto cell:main.findChildren<QWidget *>())
    if(cell->property("groupPanel").isValid()&&cell->isVisible())leaves.append(cell);
#endif
   for(int x=frame.left();x<qMin(frame.right(),frame.left()+180);++x){const QPoint point(x,frame.center().y());const auto candidate=Unbound::selectDockScope(leaves,&main,point);if(candidate.surface==column&&candidate.drop.placement==Unbound::DropPlacement::Left){hit=candidate;pointer=point;++reachable;}}
   check(reachable>=16&&hit.drop.preview.height()==frame.height(),"whole-stack left target is broad and previews the complete vertical span");
#ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
   QWidget *releasedTarget=nullptr;Qt::Edge releasedEdge=Qt::Edge(0);
   QPointer<Unbound::WorkspaceFloatingHost> retainedPool=floatingPool;
   const auto attach=floatingPool->attachRequested;
   floatingPool->attachRequested=[&](QWidget *target,Qt::Edge edge){releasedTarget=target;releasedEdge=edge;if(attach)attach(target,edge);};
   Unbound::activateNativeWindowForTest(floatingPool);settle(250);
   floatingPool->beginPointerDrag(floatingPool->mapToGlobal(QPoint(80,12)),true);
   QMouseEvent move(QEvent::MouseMove,floatingPool->mapFromGlobal(pointer),pointer,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
   QApplication::sendEvent(floatingPool,&move);
   auto preview=floatingPool->findChild<QWidget *>("unboundSnapPreview");
   check(preview&&preview->isVisible()&&preview->geometry()==hit.drop.preview,"real window-stack lookup selects the displayed stack target");
   QMouseEvent release(QEvent::MouseButtonRelease,floatingPool->mapFromGlobal(pointer),pointer,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
   QApplication::sendEvent(floatingPool,&release);settle(350);
   check(releasedTarget==column&&releasedEdge==Qt::LeftEdge,"production mouse release routes to the actual retained stack");
   if(retainedPool)retainedPool->attachRequested=attach;
#else
   if(displayed) {
    Unbound::activateNativeWindowForTest(&main);settle(250);
    const auto actual=Unbound::resolveDockDestination(floatingPool,pointer,{});
    check(actual.surface==column&&actual.drop.placement==Unbound::DropPlacement::Left,"real window-stack lookup selects the displayed stack target");
   }
   if(hit.surface&&floatingPool->attachRequested)floatingPool->attachRequested(hit.surface,Qt::LeftEdge);settle(350);
#endif
   check(binding->contains("frameEditPageMediaPool")&&Unbound::groupTreeHasTarget(binding->saved()["tree"].toObject(),key),"release route docks beside the full stack and preserves that subtree");
  }
  auto workspaces=component<Unbound::WorkspaceArrangements>(&controls);if(workspaces&&workspaces->invoke)workspaces->invoke("Restore","opengate.resolve-layout.edit");settle(1800);
  check(binding->active()&&binding->contains("frameEditPageMediaPool"),"ordinary workspace selection restores the built-in after the stack drop");
 }
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_SOURCE_RECALL")) {
  checkNativePanelNavigation(controls,main,page,binding,clips,nativePanels,check,settle);
  auto workspaces=component<Unbound::WorkspaceArrangements>(&controls);if(workspaces&&workspaces->invoke)workspaces->invoke("Restore","opengate.resolve-layout.edit");settle(1800);
 }
 if(qEnvironmentVariableIntValue("OPENGATE_TEST_SECTION_HEADERS"))
  checkSectionHeaders(controls,main,nativePanels["widgetEditSourcePlayer"],check,settle);
 auto timelineCell=main.findChild<QWidget *>("unboundGroupCell_frameConformTimelines");
 auto timelineHeader=timelineCell?timelineCell->findChild<QLabel *>("unboundGroupHeader"):nullptr;
 check(timelineHeader&&timelineHeader->isVisible(),"embedded Timeline reuses the visible draggable group title");
 auto legacyTimeline=timelineCell?timelineCell->findChild<QWidget *>("unboundTimelineHeader"):nullptr;
 check(!legacyTimeline||legacyTimeline->isHidden(),"embedded Timeline does not show a duplicate older title row");
 auto mediaCell=main.findChild<QWidget *>("unboundGroupCell_frameEditPageMediaPool");
 auto mediaHeader=mediaCell?mediaCell->findChild<QWidget *>("openGateGroupHeaderBar"):nullptr;
 check(mediaHeader&&mediaHeader->isHidden(),"tabbed Media Pool has a tab title without a repeated panel title row");
 for(auto tabs:page->findChildren<QTabWidget *>("unboundPanelTabs"))for(int index=0;index<tabs->count();++index)
  check(!tabs->tabText(index).startsWith("widget")&&!tabs->tabText(index).startsWith("frame"),"tab titles never expose internal widget identifiers");
 checkMixerPanel(controls,main,binding,nativePanels["frameConformTimelines"],mixerTitle,mixerContent,nativeFader,nativeMixerClicks,displayed,check,settle);

 auto primary=component<Unbound::FooterPanel>(&controls);check(primary&&primary->primarySurface()==&main,"primary band owner is the main workspace");
 check(toolbar->window()==&main&&footer->window()==&main,"native header and footer stay in primary window");
 check(toolbar->isVisible()&&page->isAncestorOf(toolbar),"parked native toolbar is reclaimed into the primary page's reserved top band");
 auto panelsButton=right->findChild<QToolButton *>("openGatePrimaryPanels");check(!panelsButton,"Panels uses the persistent main title bar instead of a hideable toolbar slot");
 // Exercise the actual assembled layout at several widths, rather than merely
 // checking its initial size. Native GPU painting remains a separate live gate.
 for(int width:{1400,1000,760,1400}){
  main.resize(width,900);settle(100);
  auto content=page->findChild<QWidget *>("unboundNativeArrangement");
  const QRect body(content?QRect(content->mapTo(&main,QPoint()),content->size()):QRect());
  const auto visibleTop=toolbar->visibleRegion().boundingRect();
  const QRect top(toolbar->mapTo(&main,visibleTop.topLeft()),visibleTop.size());
  const QRect bottom(footer->mapTo(&main,QPoint()),footer->size());
  check(!body.intersects(top)&&!body.intersects(bottom),"resizing keeps panel content outside visible header/footer bands");
  check(body.top()>=projectStrip.geometry().bottom(),"panel content never enters Resolve's permanent project/window strip");
  check(Unbound::workspaceViewportBounds(&main,page)==QRect(content->mapToGlobal(QPoint()),content->size()),"maximize bounds use the laid-out body below the permanent strip and toolbar");
  if(panelsButton)check(right->rect().contains(QRect(panelsButton->mapTo(right,QPoint()),panelsButton->size())),"Panels control remains inside its allocated header slot");
  if(timelineHeader&&timelineHeader->parentWidget()){
   auto row=timelineHeader->parentWidget();
   check(timelineCell->rect().contains(QRect(row->mapTo(timelineCell,QPoint()),row->size())),"single Timeline title row remains within its panel cell");
  }
 }
 main.setGeometry(frame);settle(100);
 auto update=menu?menu->findChild<QAction *>("unboundUpdateWorkspace"):nullptr;check(update&&!update->isEnabled(),"Resolve Layout cannot be updated from the menu");
 auto choices=menu?menu->findChild<QMenu *>("openGateWorkspaces"):nullptr;check(choices&&!choices->actions().isEmpty()&&choices->actions().first()->text()=="Resolve Layout","read-only Resolve Layout is pinned first");
 auto nativeTitle=left->findChild<QPushButton *>();
 auto sendTitle=[&](QEvent::Type type,QPoint point,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,point,nativeTitle->mapToGlobal(point),button,buttons,Qt::NoModifier);QApplication::sendEvent(nativeTitle,&e);};
 sendTitle(QEvent::MouseButtonPress,{5,5},Qt::LeftButton,Qt::LeftButton);sendTitle(QEvent::MouseMove,{90,5},Qt::NoButton,Qt::LeftButton);sendTitle(QEvent::MouseButtonRelease,{90,5},Qt::LeftButton,Qt::NoButton);settle();
 check(binding&&!binding->contains("frameEditPageMediaPool"),"dragging the native Media Pool title removes it from the managed tree");
 check(nativePanels["frameEditPageMediaPool"]->isHidden(),"floating Media Pool leaves no visible native placeholder");
 nativePanels["frameEditPageMediaPool"]->show();settle();check(nativePanels["frameEditPageMediaPool"]->isHidden(),"native visibility refresh cannot reopen placeholder");
 check(main.geometry()==frame,"detachment does not resize primary workspace");
 auto callers=component<Unbound::PanelCallerMenu>(&controls);
 auto visibility=[&](const char *label){QMenu flat;callers->populateFlat(&flat);bool found=false;for(auto action:flat.actions()){check(!action->menu(),"Panels inventory has no subtrees");check(action->text()!="Timeline Toolbar","Timeline toolbar is not separately arranged");if(action->text()==label){action->trigger();found=true;}}settle();check(found,label);
  if(auto body=page->findChild<QWidget *>("unboundNativeArrangement"))check(Unbound::workspaceViewportBounds(&main,page)==QRect(body->mapToGlobal(QPoint()),body->size()),"each band visibility combination updates maximize to actual content bounds");};
 auto bodyHeight=[&]{auto body=page->findChild<QWidget *>("unboundNativeArrangement");return body?body->height():-1;};
 const auto both=bodyHeight();visibility("Workspace Toolbar");const auto footerOnly=bodyHeight();
 check(footerOnly>both,"hiding header returns height to the panel area");
 visibility("Page Navigation");const auto neither=bodyHeight();check(neither>footerOnly,"hiding footer also returns its height");
 visibility("Workspace Toolbar");check(bodyHeight()<neither&&!footer->isVisible(),"header-only state reserves header with footer still hidden");
 visibility("Page Navigation");check(toolbar->isVisible()&&footer->isVisible()&&bodyHeight()==both,"both bands return to exact original allocation");
 visibility("Metadata");check(binding&&binding->contains("frameEditPageMetadata"),"Panels reveals a parked optional panel into the existing primary arrangement");
 check(nativePanels["frameEditPageMetadata"]->isHidden(),"optional panel reveal does not expose the parked native page");
 visibility("Metadata");visibility("Metadata");check(binding&&binding->selected("frameEditPageMetadata"),"optional panel hide/reveal uses the same retained placement");
 QTimer answer;answer.setInterval(10);QObject::connect(&answer,&QTimer::timeout,[&]{for(auto widget:QApplication::topLevelWidgets())if(auto dialog=qobject_cast<QInputDialog *>(widget)){dialog->setAttribute(Qt::WA_DontShowOnScreen);dialog->setTextValue("Flow Workspace");dialog->accept();}});
 answer.start();auto saveNew=menu->findChild<QAction *>("unboundSaveWorkspaceAs");if(saveNew)saveNew->trigger();settle();answer.stop();
 auto selection=controls.findChild<QComboBox *>("arrangements");const auto userId=selection?selection->currentData().toString():QString();
 check(Unbound::WorkspacePresetPolicy::writable(userId)&&selection->currentText()=="Flow Workspace","Save as New creates and selects a writable workspace");
 update=menu->findChild<QAction *>("unboundUpdateWorkspace");check(update&&update->isEnabled(),"Update Current Workspace is enabled for a user workspace");
 visibility("Workspace Toolbar");Unbound::ArrangementStore beforeUpdate;
 check(beforeUpdate.find(userId)["workspace"].toObject()["header"].toObject()["visible"].toBool(),"unsaved changes do not update the named record automatically");
 if(update)update->trigger();settle();Unbound::ArrangementStore afterUpdate;
 check(!afterUpdate.find(userId)["workspace"].toObject()["header"].toObject()["visible"].toBool(),"Update writes the current layout into only the selected user workspace");
 visibility("Workspace Toolbar");
 recordPersistenceSnapshot("before-native-return");
 auto nativeAction=menu?menu->findChild<QAction *>("unboundRestoreNativeWorkspace"):nullptr;if(nativeAction)nativeAction->trigger();settle();
 recordPersistenceSnapshot("after-native-return");
 check(binding&&!binding->active()&&page->layout()==native,"Native returns original native layout");
 check(mixerTitle->window()==&main&&mixerTitle->parentWidget()==mixerRow&&mixerRow->parentWidget()==mixer,"Native return preserves Mixer title and content owners");
 auto expandSource=controls.findChild<QPushButton *>("expand_widgetEditSourcePlayer");if(expandSource)expandSource->click();settle();
 check(nativePanels["widgetEditSourcePlayer"]->window()==&main &&
       nativePanels["widgetEditSourcePlayer"]->parentWidget()!=page &&
       nativePanels["widgetEditSourcePlayer"]->size()==Unbound::workspaceViewportBounds(&main,page).size(),
       "temporary maximize fills Native Edit inside the original window");
 Unbound::WorkspaceSettings duringNativeMaximize;check(duringNativeMaximize.data["layout_mode"]=="native","temporary maximize does not enter OpenGate mode");
 if(expandSource)expandSource->click();settle();check(nativePanels["widgetEditSourcePlayer"]->parentWidget()==page,"Native maximize restores the exact native panel parent");
 sendTitle(QEvent::MouseButtonPress,{5,5},Qt::LeftButton,Qt::LeftButton);sendTitle(QEvent::MouseMove,{90,5},Qt::NoButton,Qt::LeftButton);sendTitle(QEvent::MouseButtonRelease,{90,5},Qt::LeftButton,Qt::NoButton);settle();
 const Unbound::WorkspaceSettings state;
 check(state.data["layout_mode"]=="native" && page->layout()==native &&
       nativePanels["frameEditPageMediaPool"]->parentWidget()==page,
       "Native title drag leaves the original layout and panel ownership intact");
 if(choices&&!choices->actions().isEmpty())choices->actions().first()->trigger();settle(1800);
 check(binding&&binding->active(),"choosing Resolve Layout re-enters OpenGate through existing restoration");
 QPointer<QWidget> retainedToolbar=toolbar;
 for(const auto &id:{"frameEditPageMediaPool","frameEditPageEditIndex","widgetEditSourcePlayer","widgetEditTimelinePlayer","widgetEditInspector","frameConformTimelines","frameEditAudioMeter"}){
  auto command=controls.findChild<QPushButton *>(QString("undock_")+id);if(command)command->click();settle(200);
 }
 check(retainedToolbar&&retainedToolbar->window()==&main&&retainedToolbar->isVisible(),"detaching the last panel releases the toolbar lease before retiring the embedded page layout");
 if(!retainedToolbar)return 1;
 if(choices&&!choices->actions().isEmpty())choices->actions().first()->trigger();settle(1800);
 check(binding->active(),"complete floating arrangement can return to Resolve Layout without losing native toolbar ownership");
 update=menu->findChild<QAction *>("unboundUpdateWorkspace");check(update&&!update->isEnabled(),"Resolve Layout remains protected after returning from Native");
 auto undock=controls.findChild<QPushButton *>("undock_frameEditPageMediaPool");if(undock)undock->click();settle();
 check(binding&&!binding->contains("frameEditPageMediaPool"),"placement button also detaches the managed panel");
 visibility("Workspace Toolbar");settle();
 const auto retainedPlan=binding->saved();
 for(int i=0;i<8;++i){
  pageStack->setCurrentWidget(i%2?color:fusion);settle(180);
  check(footer->window()==&main,"page switching never transfers the global native footer to a panel");
  check(Unbound::currentWorkspacePage(&main)==(i%2?QStringLiteral("color"):QStringLiteral("fusion")),"fixture switches to the actual destination page");
  auto recovery=menu->findChild<QAction *>("unboundRestoreNativeWorkspace");check(recovery&&recovery->isChecked(),"unsupported pages truthfully display Native mode");
  pageStack->setCurrentWidget(page);settle(300);
  check(binding->active()&&binding->saved()==retainedPlan,"page return preserves the exact Edit arrangement instead of reloading a preset");
  check(nativePanels["frameEditPageMediaPool"]->isHidden(),"page return cannot resurrect a floated panel vacancy");
 }
 }
 check(page->layout()==native,"shutdown returns exact native layout ownership");
 recordPersistenceSnapshot("before-restart");
 QProcess child;child.setProgram(app.applicationFilePath());QStringList childArguments{"--restart-check"};
#ifdef OPENGATE_TEST_PRODUCTION_BOOTSTRAP
 childArguments.append(app.arguments().last());
#endif
 child.setArguments(childArguments);child.start();
 check(child.waitForFinished(30000),"fresh-process managed restart completes");
 const auto childErrors=child.readAllStandardError();if(!childErrors.isEmpty())std::fprintf(stderr,"%s",childErrors.constData());
 check(child.exitStatus()==QProcess::NormalExit&&child.exitCode()==0,"last working OpenGate arrangement persists across a new process");
 if(failures){files.setAutoRemove(false);std::fprintf(stderr,"Fixture logs retained: %s\n",qPrintable(files.path()));}
 if(!failures)std::puts("PASS: first open -> managed undock/reclaim -> Native -> OpenGate, primary bands and immutable default");return failures?1:0;
}
