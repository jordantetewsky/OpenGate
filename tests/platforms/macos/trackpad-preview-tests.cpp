// SPDX-License-Identifier: MIT
#define OPENGATE_INPUT_CUSTOMIZATION_PREVIEW 1
#include "../../../src/core/inputcustomizationpanel.h"
#include "../../../src/core/trackpadgesturesession.h"
#include "../../../src/core/trackpadcontactevidence.h"
#include "../../../src/core/trackpaddragmotion.h"
#include "../../../src/platforms/macos/trackpadmoveviewport.h"
#include <QGraphicsScene>
#include <QApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    // Exercise the same native viewport wheel delivery used by clip follow.
    struct WheelObserver : QObject {
        int count=0,pixels=0;
        bool eventFilter(QObject *,QEvent *event) override {
            if(event->type()!=QEvent::Wheel)return false;
            auto *wheel=static_cast<QWheelEvent *>(event);
            assert(wheel->modifiers()==Qt::NoModifier && wheel->pixelDelta().y()==0);
            ++count;pixels=wheel->pixelDelta().x();event->accept();return true;
        }
    } observer;
    QGraphicsScene rootScene;
    QGraphicsView root(&rootScene);root.setAttribute(Qt::WA_DontShowOnScreen);root.resize(620,300);
    auto *tracks=new QGraphicsView;tracks->resize(400,200);rootScene.addWidget(tracks);root.show();tracks->show();
    root.viewport()->installEventFilter(&observer);
    Unbound::TrackpadMoveViewport follower;
    follower.reveal(tracks,&root,QRect(100,10,100,20),1);assert(observer.count==0);
    follower.reveal(tracks,&root,QRect(380,10,100,20),1);assert(observer.count==1 && observer.pixels<0);
    follower.reveal(tracks,&root,QRect(380,10,100,20),1);assert(observer.count==1);
    follower.reveal(tracks,&root,QRect(-4,10,100,20),-1);assert(observer.count==2 && observer.pixels>0);
    follower.reveal(tracks,&root,QRect(380,10,100,20),1,Unbound::ClipMoveFollow::PageJump);
    assert(observer.count==3 && observer.pixels<-300);
    follower.reveal(tracks,&root,QRect(380,10,100,20),1,Unbound::ClipMoveFollow::Off);
    assert(observer.count==3);
    follower.reset();
    QWidget timelineOptions;timelineOptions.setObjectName("btnEditToolbarPreferences");
    QMenu options(&timelineOptions);auto *fixed=options.addAction("Fixed Playhead");fixed->setCheckable(true);
    follower.begin(Unbound::ClipMoveFollow::Smooth);assert(fixed->isChecked());
    follower.reveal(tracks,&root,QRect(380,10,100,20),1);assert(observer.count==3);
    follower.reset();assert(!fixed->isChecked());
    fixed->setChecked(true);follower.begin(Unbound::ClipMoveFollow::PageJump);assert(!fixed->isChecked());
    follower.reveal(tracks,&root,QRect(380,10,100,20),1,Unbound::ClipMoveFollow::PageJump);assert(observer.count==4);
    follower.reveal(tracks,&root,QRect(385,10,100,20),1,Unbound::ClipMoveFollow::PageJump);assert(observer.count==4);
    follower.reveal(tracks,&root,QRect(100,10,100,20),1,Unbound::ClipMoveFollow::PageJump);
    follower.reveal(tracks,&root,QRect(380,10,100,20),1,Unbound::ClipMoveFollow::PageJump);assert(observer.count==5);
    follower.reset();assert(fixed->isChecked());
    root.hide();
    const auto moveArt=[](double phase){QImage image(360,140,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
        QPainter painter(&image);Unbound::TrackpadGestureArt::draw(painter,QRectF(0,0,360,140),"Drag Selected Clips",phase,false);painter.end();return image;};
    assert(moveArt(7.)!=moveArt(9.) && moveArt(-7.)!=moveArt(-9.));
    QTemporaryDir directory;
    assert(directory.isValid());
    const auto path=directory.filePath("TrackpadPhysics.json");
    auto settings=std::make_shared<Unbound::TrackpadPreferences>(path);
    auto profiles=std::make_shared<Unbound::SpeedEditorProfiles>(directory.filePath("SpeedEditorProfiles.json"));
    QWidget page;
    Unbound::InputCustomizationPanel panel([](QWidget *parent,QString &){return new QDialog(parent);},profiles,{},settings);
    QString error;
    auto *tabs=qobject_cast<QTabWidget *>(panel.ensure(&page,error));
    assert(tabs && tabs->count()==3 && tabs->tabText(2)=="Trackpad Physics");
    auto *trackpad=tabs->widget(2);
    auto *enabled=trackpad->findChild<QCheckBox *>("trackpadEnabled");
    assert(enabled && !enabled->isChecked());
    auto *advanced=trackpad->findChild<QToolButton *>("trackpadAdvancedToggle");
    auto *controls=trackpad->findChild<QScrollArea *>("trackpadAdvancedControls");
    assert(advanced && controls && controls->isHidden() && !advanced->isChecked() && advanced->iconSize()==QSize(12,12));
    const auto *speed=controls->findChild<QComboBox *>("trackpadPreviewSpeed");
    assert(speed && controls->findChild<QWidget *>("trackpadJogDiagnostics"));
    advanced->click();assert(!controls->isHidden() && advanced->isChecked());
    advanced->click();assert(controls->isHidden() && !advanced->isChecked() && advanced->iconSize()==QSize(12,12));
    for(auto *button:trackpad->findChildren<QPushButton *>())assert(button->text()!="Preview Selected Gesture");
    trackpad->resize(1600,900);trackpad->layout()->activate();trackpad->grab();
    auto *directionPad=trackpad->findChild<QWidget *>("trackpadDirectionPad");
    auto *preview=trackpad->findChild<QWidget *>("trackpadMotionPreview");
    auto *assignmentTable=trackpad->findChild<QTreeWidget *>("trackpadActiveGestureAssignments");
    assert(directionPad && preview && assignmentTable);
    assert(directionPad->width()<=1250 && directionPad->height()<340);
    assert(std::abs(preview->mapTo(directionPad,preview->rect().center()).x()-directionPad->rect().center().x())<10);
    assert(assignmentTable->mapTo(trackpad,QPoint()).y()-directionPad->mapTo(trackpad,QPoint(0,directionPad->height())).y()<130);
    assert(trackpad->findChild<QPushButton *>("trackpadAssignment_clockwise")->isHidden());
    assert(trackpad->findChild<QPushButton *>("trackpadAssignment_right")->text().contains("Right swipe or clockwise rotation"));
    assert(trackpad->findChild<QPushButton *>("trackpadAssignment_left")->text().contains("Left swipe or counterclockwise rotation"));
    Unbound::TrackpadContactEvidence evidence;
    Unbound::TrackpadPhysics::Sample sample{1,.5,.5,3,1};sample.rawContacts=4;
    assert(evidence.observe(sample,1.002).isEmpty());
    assert(evidence.admitted(1.03)>29);
    evidence.routedAxis(Unbound::TrackpadPhysics::Axis::Horizontal,1.03);
    evidence.routedAxis(Unbound::TrackpadPhysics::Axis::Circular,1.06);
    assert(evidence.firstDelivery(1.04,"Timeline Jog",1)["route_to_delivery_ms"].toDouble()>9);
    assert(evidence.firstDelivery(1.05,"Timeline Jog",1).isEmpty());
    assert(evidence.firstDelivery(1.06,"Timeline Jog",-1)["direction_change"].toInt()==1);
    assert(evidence.firstDelivery(1.07,"Timeline Jog",-1).isEmpty());
    sample.time=1.1;sample.fingers=0;sample.rawContacts=0;
    const auto contactSummary=evidence.observe(sample,1.102);
    assert(contactSummary["peak_fingers"].toInt()==3 && contactSummary["peak_raw_contacts"].toInt()==4);
    assert(contactSummary["contact_changes"].toArray().size()==2);
    assert(contactSummary["axis_changes"].toArray().size()==2);
    auto *haptic=trackpad->findChild<QCheckBox *>("trackpadHapticFrames");assert(haptic && !haptic->isChecked());haptic->click();
    auto *flick=trackpad->findChild<QCheckBox *>("trackpadFlickEnabled");assert(flick && flick->isChecked() && !controls->isAncestorOf(flick));
    assert(settings->value().motion.flickHalfLife==0.28);
    auto *pinch=trackpad->findChild<QCheckBox *>("trackpadPinchZoom");assert(pinch && pinch->isChecked());
    pinch->click();assert(!settings->value().pinchZoom);
    flick->click();assert(!settings->value().flickEnabled);
    auto *followMode=trackpad->findChild<QComboBox *>("trackpadClipMoveFollow");assert(followMode && followMode->currentIndex()==int(Unbound::ClipMoveFollow::PageJump));
    followMode->setCurrentIndex(int(Unbound::ClipMoveFollow::Off));
    assert(settings->value().clipMoveFollow==Unbound::ClipMoveFollow::Off);
    followMode->setCurrentIndex(int(Unbound::ClipMoveFollow::PageJump));
    auto *save=trackpad->findChild<QPushButton *>("trackpadSave");assert(save && !save->isEnabled());
    auto *footer=dynamic_cast<Unbound::ProfileEditFooter *>(save->parentWidget());assert(footer);
    tabs->setCurrentIndex(2);tabs->resize(900,500);tabs->show();QApplication::processEvents();
    trackpad->layout()->activate();
    assert(footer->geometry().bottom()<=trackpad->height() && footer->isVisibleTo(trackpad) && !qobject_cast<QScrollArea *>(footer->parentWidget()));
    enabled->click();
    assert(settings->value().enabled);
    auto *three=trackpad->findChild<QComboBox *>("trackpadThreeMode");
    auto *four=trackpad->findChild<QComboBox *>("trackpadFourMode");
    assert(three && four);
    three->setCurrentIndex(int(Unbound::TrackpadPhysics::Mode::Circular));
    four->setCurrentIndex(int(Unbound::TrackpadPhysics::Mode::Circular));
    assert(settings->value().motion.three!=Unbound::TrackpadPhysics::Mode::Circular);
    auto *dragKey=trackpad->findChild<QPushButton *>("trackpadVerticalDragKey");
    assert(dragKey && dragKey->text()=="Shift");
    dragKey->click();
    QKeyEvent capture(QEvent::KeyPress,Qt::Key_V,Qt::NoModifier);
    QApplication::sendEvent(dragKey,&capture);
    assert(settings->value().verticalDragKey==Qt::Key_Shift);
    auto *fingers=trackpad->findChild<QComboBox *>("trackpadAssignmentFingers");
    auto *table=trackpad->findChild<QTreeWidget *>("trackpadActiveGestureAssignments");
    auto *assign=trackpad->findChild<QPushButton *>("trackpadAssignClipDrag");
    assert(fingers && table && assign);
    fingers->setCurrentIndex(1);
    table->setCurrentItem(table->topLevelItem(1));
    assert(assign->isEnabled());
    assign->click();
    assert(assign->text()=="Remove Drag Clips");
    save->click();assert(!save->isEnabled());
    Unbound::TrackpadPreferences restored(path);
    assert(restored.value().verticalDragKey==Qt::Key_V);
    Unbound::TrackpadGestureSession dragSession;
    dragSession.begin(restored.value().bindings,4,"edit:timeline:video","video",Unbound::TrackpadGestureSession::Route::None,true);
    for(const auto &direction:Unbound::TrackpadGestureBindings::clipDragDirections())
        assert(dragSession.resolve(direction,1).kind==Unbound::TrackpadGestureSession::Route::ClipDrag);
    assert(dragSession.resolve("up",1).kind==Unbound::TrackpadGestureSession::Route::None);
    assign->click();
    save->click();
    assert(settings->value().bindings.isEmpty());
    Unbound::TrackpadDragMotion drag;
    QKeyEvent down(QEvent::KeyPress,Qt::Key_V,Qt::NoModifier);
    QKeyEvent up(QEvent::KeyRelease,Qt::Key_V,Qt::NoModifier);
    const QSize screen(1000,800);
    assert(!drag.handleKey(down));
    drag.begin(Unbound::TrackpadDragMotion::Mode::Switchable,restored.value().verticalDragKey);
    assert(drag.displacement({.1,.1},false,0,100,screen)==QPointF(100,0));
    assert(drag.handleKey(down));
    assert(drag.displacement({.1,.1},false,0,100,screen)==QPointF(0,-80));
    assert(drag.displacement({.1,.1},true,-5,100,screen)==QPointF(0,40));
    assert(drag.handleKey(up));
    assert(drag.displacement({.1,.1},true,5,100,screen)==QPointF(50,0));
    assert(drag.handleKey(down));
    drag.finish();
    assert(drag.handleKey(up) && !drag.handleKey(down));
    assert(restored.value().clipMoveFollow==Unbound::ClipMoveFollow::PageJump);
    assert(restored.value().hapticFrames && restored.value().enabled && !restored.value().flickEnabled && !restored.value().pinchZoom && restored.value().motion.three==Unbound::TrackpadPhysics::Mode::Circular &&
           restored.value().motion.four==Unbound::TrackpadPhysics::Mode::Circular);
    enabled->click();
    assert(!Unbound::TrackpadPreferences(path).value().enabled);
    using Bindings=Unbound::TrackpadGestureBindings;
    using Session=Unbound::TrackpadGestureSession;
    auto value=settings->value();
    Bindings::assign(value.bindings,3,"audio","up",{{"type","command"},{"id","gainUp"},{"label","Increase Gain"},{"repeat",true}});
    Bindings::assign(value.bindings,3,"audio","down",{{"type","command"},{"id","gainDown"},{"label","Decrease Gain"},{"repeat",false}});
    assert(settings->save(value).isEmpty());
    assert(Unbound::TrackpadPreferences(path).value().bindings==value.bindings);
    Session session;session.begin(value.bindings,3,"default");
    assert(session.resolve("right",1).kind==Session::Route::Jog);
    assert(session.resolve("up",1).kind==Session::Route::None);
    for(auto kind:{Session::Route::Roll,Session::Route::TrimIn,Session::Route::TrimOut}) {
        session.begin({},3,"edit:timeline:default","default",kind);
        assert(session.resolve("clockwise",1).kind==kind);
        assert(session.resolve("left",1).kind==kind);
        assert(session.resolve("up",1).kind==Session::Route::None);
        assert(session.usedCustom());
    }
    session.begin({},3,"edit:timeline:default","selected");
    assert(session.resolve("clockwise",1).kind==Session::Route::Jog);
    assert(!session.usedCustom());
    session.begin(value.bindings,3,"audio");
    assert(session.resolve("up",2).id=="gainUp");
    assert(session.resolve("up",2.04).kind==Session::Route::None);
    assert(session.resolve("up",2.12).id=="gainUp");
    assert(session.resolve("down",2.25).id=="gainDown");
    assert(session.resolve("down",2.4).kind==Session::Route::None);
    assert(session.usedCustom());
    auto *context=trackpad->findChild<QComboBox *>("trackpadAssignmentContext");
    assert(context && trackpad->findChild<QPushButton *>("trackpadAssignment_clockwise"));
    const auto colorScope=Bindings::contextKey("color","viewer","default");
    Bindings::assign(value.bindings,3,colorScope,"up",{{"type","command"},{"id","colorAction"},{"label","Color action"},{"repeat",false}});
    assert(Bindings::valid(value.bindings));
    assert(Bindings::commandIds(value.bindings).contains("colorAction"));
    assert(Bindings::hasPage(value.bindings,3,"color"));
    assert(!Bindings::hasPage(value.bindings,4,"color"));
    session.begin(value.bindings,3,colorScope);
    assert(session.resolve("up",3).id=="colorAction");
    assert(session.resolve("right",3.2).kind==Session::Route::None);
    session.begin(value.bindings,3,Bindings::contextKey("color","timeline","audio"));
    assert(session.resolve("up",4).kind==Session::Route::None);
    session.begin(value.bindings,3,Bindings::contextKey("edit","timeline","audio"));
    assert(session.resolve("up",5).id=="gainUp");
    assert(trackpad->findChild<QComboBox *>("trackpadAssignmentPage"));
    assert(trackpad->findChild<QComboBox *>("trackpadAssignmentPanel"));
    Bindings::assign(value.bindings,3,"audio","up",{{"type","audio-level"}});
    Bindings::assign(value.bindings,3,"audio","down",{{"type","audio-level"}});
    Bindings::assign(value.bindings,4,"audio","clockwise",{{"type","audio-level"}});
    Bindings::assign(value.bindings,4,"audio","counterclockwise",{{"type","audio-level"}});
    assert(Bindings::valid(value.bindings));
    session.begin(value.bindings,3,Bindings::contextKey("edit","timeline","audio"));
    assert(session.resolve("up",6).kind==Session::Route::AudioLevel);
    assert(session.resolve("down",6.01).kind==Session::Route::AudioLevel);
    assert(session.usedCustom());
    session.begin(value.bindings,3,"default");assert(session.resolve("up",7).kind==Session::Route::None);
    session.begin(value.bindings,4,"audio");assert(session.resolve("clockwise",8).kind==Session::Route::AudioLevel);
    assert(session.resolve("counterclockwise",8.1).kind==Session::Route::AudioLevel);
    Bindings::assign(value.bindings,3,"shift+selected","clockwise",{{"type","audio-level"}});
    Bindings::assign(value.bindings,3,"shift+selected","counterclockwise",{{"type","audio-level"}});
    assert(Bindings::valid(value.bindings));
    const auto shiftedAudio=Bindings::contextKey("edit","timeline",Bindings::combinedLayer("shift","audio"));
    session.begin(value.bindings,3,shiftedAudio,"audio");assert(session.resolve("clockwise",9).kind==Session::Route::AudioLevel);
    assert(session.resolve("counterclockwise",9.1).kind==Session::Route::AudioLevel);
    session.begin(value.bindings,3,"audio");assert(session.resolve("clockwise",10).kind==Session::Route::Jog);
    session.begin(value.bindings,3,"shift");assert(session.resolve("clockwise",11).kind==Session::Route::Jog);
    // Resolve's native previous/next-clip commands (Up/Down Arrow) are
    // distinct from the similarly named Extend Edit Selection operations.
    QJsonObject navigation;
    Bindings::assignPair(navigation,3,"shift","left",{{"type","command"},{"id","controlClipPrev"},{"label","Previous Clip"}});
    Bindings::assignPair(navigation,3,"shift","right",{{"type","command"},{"id","controlClipNext"},{"label","Next Clip"}});
    session.begin(navigation,3,"shift",{},Session::Route::None,true);
    const auto previous=session.resolve("counterclockwise",12.);
    const auto next=session.resolve("clockwise",12.2);
    assert(previous.id=="controlClipPrev" && previous.label=="Previous Clip (Edit Point)");
    assert(next.id=="controlClipNext" && next.label=="Next Clip (Edit Point)");
    assert(Bindings::commandDisplayLabel({{"id","trimExtendEditSelectionToNextEdit"},{"label","Next Edit"}})=="Extend Edit Selection to Next Edit");
    for (const auto &pair : {qMakePair(QString("controlClipPrev"),QString("controlClipNext")),
                             qMakePair(QString("controlMarkersPrev"),QString("controlMarkersNext"))}) {
        QJsonObject mapped;
        Bindings::assignPair(mapped,3,"shift","left",{{"type","command"},{"id",pair.first},{"label","Previous"},{"repeat",false}});
        Bindings::assignPair(mapped,3,"shift","right",{{"type","command"},{"id",pair.second},{"label","Next"},{"repeat",false}});
        session.begin(mapped,3,"shift",{},Session::Route::None,true);
        assert(session.resolve("clockwise",13.).id==pair.second);
        assert(session.resolve("clockwise",13.05).kind==Session::Route::None);
        assert(session.resolve("clockwise",13.12).id==pair.second);
        assert(session.resolve("counterclockwise",13.13).id==pair.first);
        assert(session.resolve("left",13.25).id==pair.first);
        session.end();
        assert(session.resolve("left",14.).kind==Session::Route::None);
    }
    {
        Unbound::TrackpadMotionPreview loop(nullptr);
        loop.setAttribute(Qt::WA_DontShowOnScreen);
        loop.resize(230,132);
        loop.setPreviewSpeed(2.);
        loop.selectGesture("left","Previous Marker");
        loop.show();
        QEventLoop wait;
        QTimer::singleShot(800,&wait,&QEventLoop::quit);
        wait.exec();
        const auto frame=loop.grab().toImage();
        QTimer::singleShot(130,&wait,&QEventLoop::quit);
        wait.exec();
        assert(loop.grab().toImage()!=frame);
        loop.hide();
    }
    const auto original=settings->activeId();
    const auto originalBindings=settings->value().bindings;
    assert(settings->create("Editing",false).isEmpty());
    assert(!settings->value().pinchZoom && settings->value().clipMoveFollow==Unbound::ClipMoveFollow::PageJump);
    const auto second=settings->activeId();assert(second!=original && settings->value().bindings.isEmpty());
    auto separate=settings->value();separate.motion.circularSensitivity=41;assert(settings->save(separate).isEmpty());
    assert(settings->select(original).isEmpty());assert(settings->value().bindings==originalBindings && !settings->value().pinchZoom && settings->value().clipMoveFollow==Unbound::ClipMoveFollow::PageJump);
    assert(settings->select(second).isEmpty() && settings->value().motion.circularSensitivity==41);
    assert(settings->rename("Editing two").isEmpty());
    assert(Unbound::TrackpadPreferences(path).activeId()==second);
    assert(settings->remove().isEmpty() && settings->activeId()==original);
    assert(settings->value().bindings==originalBindings);
    const auto exportPath=directory.filePath("Export.json");assert(settings->exportProfile(exportPath).isEmpty());
    Unbound::TrackpadPreferences imported(directory.filePath("ImportedSettings.json"));
    assert(imported.importProfile(exportPath).isEmpty());assert(imported.value().bindings==settings->value().bindings && imported.value().clipMoveFollow==Unbound::ClipMoveFollow::PageJump);
    QJsonObject paired;
    Bindings::assign(paired,3,"default","left",{{"type","none"}});
    Bindings::assign(paired,3,"default","counterclockwise",{{"type","move-clips"}});
    assert(Bindings::resolve(paired,3,"default","left",true)["type"]=="move-clips");
    assert(Bindings::resolve(paired,3,"default","counterclockwise",true)["type"]=="move-clips");
    Bindings::assignPair(paired,3,"default","left",{{"type","jog"}});
    assert(Bindings::resolve(paired,3,"default","counterclockwise",true)["type"]=="jog");
    session.begin(paired,3,"default","selected",Session::Route::None,true);
    assert(session.resolve("left",30).kind==Session::Route::Jog && session.resolve("counterclockwise",31).kind==Session::Route::Jog);
    for(const auto &direction:Bindings::gestures())Bindings::assign(paired,3,"shift",direction,Bindings::mouseDragBinding());
    session.begin(paired,3,"shift","default",Session::Route::None,true);
    assert(session.resolve("up",32).kind==Session::Route::MouseDrag && session.resolve("clockwise",33).kind==Session::Route::MouseDrag);
    QString global="First";int creations=0;QTabWidget *synchronizedTabs=nullptr;
    Unbound::InputCustomizationPanel synchronized([&](QWidget *parent,QString &){
        ++creations;if(synchronizedTabs){
            assert(synchronizedTabs->count()==3);
            assert(synchronizedTabs->widget(0)->objectName()=="openGateKeyboardPresetTransition");
        }
        auto *editor=new QDialog(parent);auto *label=new QLabel(global,editor);label->setObjectName("lblPresetName");return editor;
    },profiles,{},settings);
    synchronized.setActiveKeyboardPreset(global);synchronizedTabs=qobject_cast<QTabWidget *>(synchronized.ensure(&page,error));assert(synchronizedTabs && creations==1);
    auto *deviceTab=synchronizedTabs->widget(1);auto *gestureTab=synchronizedTabs->widget(2);
    global="Second";synchronized.setActiveKeyboardPreset(global);synchronized.recalled();
    assert(creations==2 && synchronizedTabs->widget(1)==deviceTab && synchronizedTabs->widget(2)==gestureTab);
    assert(synchronizedTabs->widget(0)->findChild<QLabel *>("lblPresetName")->text()==global);
    auto *dirtySave=new QPushButton("Save",synchronizedTabs->widget(0));dirtySave->setEnabled(true);
    global="Third";synchronized.setActiveKeyboardPreset(global);synchronized.recalled();assert(creations==2);
    dirtySave->setEnabled(false);synchronized.recalled();assert(creations==3);
    std::puts("Trackpad preview profiles, context, command cadence and gesture persistence passed");
}
