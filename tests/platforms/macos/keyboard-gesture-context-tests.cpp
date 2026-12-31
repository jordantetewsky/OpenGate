// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/keyboardgestureinput.h"
#include "../../core/colors/markerholdchecks.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QEventLoop>
#include <QTimer>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsTextItem>
#include <cassert>
#include <cstdio>

// Resolve's clip rename can keep focus on a custom canvas instead of exposing
// a QLineEdit. Record delivered text while using that same widget identity.
class ClipCanvas : public QWidget {
public:
    using QWidget::QWidget;
    QString typed;
protected:
    void keyPressEvent(QKeyEvent *event) override {typed+=event->text();event->accept();}
};

int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir directory;assert(directory.isValid());
    qputenv("UNBOUND_DIAGNOSTICS_DIR",directory.path().toUtf8());
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",directory.filePath("ColorDisplay.json").toUtf8());
    QWidget main;main.setObjectName("UiMainWindow");main.resize(600,500);
    QWidget edit(&main);edit.setObjectName("WStackPage_Conform");edit.setGeometry(main.rect());
    QWidget pool(&edit);pool.setObjectName("frameEditPageMediaPool");pool.setGeometry(0,0,300,250);
    ClipCanvas clips(&pool);clips.setObjectName("mediaPoolClipView");clips.setGeometry(pool.rect());clips.setFocusPolicy(Qt::StrongFocus);
    QWidget timeline(&edit);timeline.setObjectName("frameConformTimelines");timeline.setGeometry(300,0,300,250);
    ClipCanvas timelineCanvas(&timeline);timelineCanvas.setGeometry(timeline.rect());timelineCanvas.setFocusPolicy(Qt::StrongFocus);
    Unbound::KeyboardDoubleTapProfiles doubles(directory.filePath("doubles.json"));
    Unbound::KeyboardHeldEditProfiles holds(directory.filePath("holds.json"));
    using HeldOperation=Unbound::KeyboardHeldEditSession::Operation;
    assert(holds.assignHold("Editing",QKeySequence(Qt::Key_Z),HeldOperation::Zoom).isEmpty());
    assert(Unbound::KeyboardHeldEditProfiles(directory.filePath("holds.json")).binding(
        "Editing",QKeySequence(Qt::Key_Z)).operation==HeldOperation::Zoom);
    assert(doubles.assign("Editing",QKeySequence(Qt::Key_E),"clipToggleClipEnabled","Enable / Disable Clip").isEmpty());
    assert(doubles.assign("Editing",QKeySequence(Qt::Key_R),"undo","Undo").isEmpty());
    assert(doubles.assign("Editing",QKeySequence(Qt::Key_T),"editTrim","Trim Mode").isEmpty());
    Unbound::KeyboardChordProfiles chords(directory.filePath("chords.json"));
    Unbound::KeyboardChord chord{{Qt::Key_I,Qt::Key_O},0};Unbound::KeyboardChordProfiles::Layer layer;
    layer.bindings[chord.id()]=QJsonObject{{"window",100},{"hold",300},{"assignments",QJsonObject{{"EditTimeline",QJsonObject{{"command","markResetInOut"},{"label","Clear In and Out"},{"behavior","press"}}}}}};
    assert(chords.save("Editing",layer).isEmpty());
    Unbound::KeyboardHeldEditAdapter adapter([]{return QString();},nullptr);
    Unbound::GestureSpeedShortcut speedKeys(directory.filePath("speed.json"));
    assert(speedKeys.save("Editing",QKeySequence(Qt::Key_B)));
    using Action=Unbound::GestureSpeed::Action;
    auto speedAction=Action::None;
    Unbound::KeyboardGestureInput input([]{return QString("Editing");},doubles,holds,adapter,nullptr,
        [](const QSet<QString> &ids){return Unbound::NativeCommandDescriptors{}.capture(ids).commands;},
        []{return true;},&chords,speedKeys,Unbound::NativeCommandDispatch([]{return true;}));
    input.gestureSpeedAction=[&]{return speedAction;};
    main.show();QApplication::setActiveWindow(&main);clips.setFocus();app.processEvents();input.refresh();
    assert(QApplication::focusWidget()==&clips);
    auto tap=[&](QWidget *target,int key,const QString &text){
        QKeyEvent override(QEvent::ShortcutOverride,key,Qt::NoModifier,text);override.ignore();QApplication::sendEvent(target,&override);
        QKeyEvent down(QEvent::KeyPress,key,Qt::NoModifier,text);QApplication::sendEvent(target,&down);
        QKeyEvent up(QEvent::KeyRelease,key,Qt::NoModifier,text);QApplication::sendEvent(target,&up);
        return override.isAccepted();
    };
    assert(!tap(&clips,Qt::Key_E,"e"));assert(!tap(&clips,Qt::Key_E,"e"));assert(clips.typed=="ee");
    timelineCanvas.setFocus();app.processEvents();
    // With the keyboard editor closed, the catalog supplies the saved ID.
    // Only the native Trim Mode action is present in the Edit menu.
    QMenu trimMenu(&main);
    auto *trim=new UiMenuItemAction("Trim Mode",&trimMenu);
    trim->setObjectName("trimTrimMode");
    trimMenu.addAction(trim);
    int trimCount=0;
    QObject::connect(trim,&QAction::triggered,[&]{++trimCount;});
    assert(tap(&timelineCanvas,Qt::Key_T,"t"));
    assert(tap(&timelineCanvas,Qt::Key_T,"t"));
    assert(trimCount==1 && timelineCanvas.typed.isEmpty());
    assert(tap(&timelineCanvas,Qt::Key_T,"t"));
    QEventLoop single;
    QTimer::singleShot(180,&single,&QEventLoop::quit);
    single.exec();
    assert(trimCount==1 && timelineCanvas.typed=="t");
    timelineCanvas.typed.clear();
    assert(tap(&timelineCanvas,Qt::Key_E,"e"));assert(tap(&timelineCanvas,Qt::Key_E,"e"));assert(timelineCanvas.typed.isEmpty());
    const auto keyEdge=[](QWidget *target,QEvent::Type type,int key,const QString &text){QKeyEvent event(type,key,Qt::NoModifier,text);QApplication::sendEvent(target,&event);};
    QList<int> zoomSteps;
    adapter.zoom=[&](int steps,bool finish) {
        if(finish)zoomSteps.append(steps);
        return QString{};
    };
    keyEdge(&timelineCanvas,QEvent::KeyPress,Qt::Key_Z,"z");
    assert(adapter.active() && Unbound::KeyboardHeldJogCapture::offer(-3));
    keyEdge(&timelineCanvas,QEvent::KeyRelease,Qt::Key_Z,"z");
    assert(!adapter.active() && zoomSteps==QList<int>{-3} && !Unbound::KeyboardHeldJogCapture::offer(1));
    keyEdge(&timelineCanvas,QEvent::KeyPress,Qt::Key_I,"i");keyEdge(&timelineCanvas,QEvent::KeyPress,Qt::Key_O,"o");keyEdge(&timelineCanvas,QEvent::KeyRelease,Qt::Key_I,"i");keyEdge(&timelineCanvas,QEvent::KeyRelease,Qt::Key_O,"o");assert(timelineCanvas.typed.isEmpty());
    assert(tap(&timelineCanvas,Qt::Key_I,"i"));assert(timelineCanvas.typed=="i");timelineCanvas.typed.clear();
    clips.setFocus();app.processEvents();assert(!tap(&clips,Qt::Key_I,"i"));assert(!tap(&clips,Qt::Key_O,"o"));assert(clips.typed=="eeio");clips.typed="ee";
    timelineCanvas.setFocus();app.processEvents();
    // With I assigned to both a chord and Double Tap, a subsequent press can
    // still form I+O. A completed chord resolves the earlier individual tap.
    assert(doubles.assign("Editing",QKeySequence(Qt::Key_I),"undo","Undo").isEmpty());
    assert(doubles.setIntervalMs("Editing",80).isEmpty());input.refresh();
    assert(tap(&timelineCanvas,Qt::Key_I,"i"));
    keyEdge(&timelineCanvas,QEvent::KeyPress,Qt::Key_I,"i");
    keyEdge(&timelineCanvas,QEvent::KeyPress,Qt::Key_O,"o");
    keyEdge(&timelineCanvas,QEvent::KeyRelease,Qt::Key_I,"i");keyEdge(&timelineCanvas,QEvent::KeyRelease,Qt::Key_O,"o");
    assert(timelineCanvas.typed=="i");timelineCanvas.typed.clear();
    assert(tap(&timelineCanvas,Qt::Key_I,"i"));
    keyEdge(&timelineCanvas,QEvent::KeyPress,Qt::Key_I,"i");
    QEventLoop wait;QTimer::singleShot(90,&wait,&QEventLoop::quit);wait.exec();
    keyEdge(&timelineCanvas,QEvent::KeyRelease,Qt::Key_I,"i");
    assert(timelineCanvas.typed.isEmpty());
    // A pending timeline tap must never combine with the first rename character.
    assert(tap(&timelineCanvas,Qt::Key_E,"e"));clips.setFocus();app.processEvents();
    assert(!tap(&clips,Qt::Key_E,"e"));assert(clips.typed=="eee");
    // Application-wide Double Tap still works outside text editing, while a
    // graphics-scene inline editor is protected even with unchanged QWidget focus.
    assert(tap(&clips,Qt::Key_R,"r"));assert(tap(&clips,Qt::Key_R,"r"));assert(clips.typed=="eee");
    QGraphicsScene scene;auto *text=scene.addText("");text->setTextInteractionFlags(Qt::TextEditorInteraction);
    QGraphicsView view(&scene,&pool);view.setGeometry(pool.rect());view.show();view.setFocus();text->setFocus();app.processEvents();
    assert(Unbound::textEditor(QApplication::focusWidget()));
    tap(&view,Qt::Key_R,"r");tap(&view,Qt::Key_R,"r");assert(text->toPlainText()=="rr");
    speedAction=Action::Jog;
    tap(&view,Qt::Key_B,"b");
    assert(text->toPlainText()=="rrb");
    assert(Unbound::GestureSpeed::session().mode(Action::Jog)==Unbound::GestureSpeed::Mode::Normal);
    timelineCanvas.setFocus();
    app.processEvents();
    timelineCanvas.typed.clear();
    assert(tap(&timelineCanvas,Qt::Key_B,"b") && timelineCanvas.typed.isEmpty());
    auto &modes=Unbound::GestureSpeed::session();
    assert(modes.mode(Action::Jog)==Unbound::GestureSpeed::Mode::Fast);
    speedAction=Action::Drag;
    assert(tap(&timelineCanvas,Qt::Key_B,"b") && timelineCanvas.typed.isEmpty());
    assert(modes.mode(Action::Drag)==Unbound::GestureSpeed::Mode::Fast);
    ClipCanvas viewer(&edit);
    viewer.setObjectName("widgetEditSourcePlayer");
    viewer.setGeometry(0,250,300,250);
    viewer.show();
    viewer.setFocusPolicy(Qt::StrongFocus);
    viewer.setFocus();
    app.processEvents();
    speedAction=Action::Jog;
    assert(tap(&viewer,Qt::Key_B,"b") && viewer.typed.isEmpty());
    assert(modes.mode(Action::Jog)==Unbound::GestureSpeed::Mode::Fine);
    viewer.clearFocus();
    app.processEvents();
    assert(!QApplication::focusWidget());
    assert(tap(&viewer,Qt::Key_B,"b") && viewer.typed.isEmpty());
    assert(modes.mode(Action::Jog)==Unbound::GestureSpeed::Mode::Normal);
    assert(modes.mode(Action::Drag)==Unbound::GestureSpeed::Mode::Fast);
    timelineCanvas.setFocus();
    app.processEvents();
    speedAction=Action::None;
    assert(!tap(&timelineCanvas,Qt::Key_B,"b") && timelineCanvas.typed=="b");
    timelineCanvas.typed.clear();
    markerHoldChecks(input,main,edit,timelineCanvas,directory.path());
    Unbound::flushDiagnostics();
    std::puts("PASS: double T invokes Trim Mode once and single T reaches the canvas once with the keyboard editor closed");
    std::puts("PASS: Timeline Double Tap is scoped before capture; custom clip canvas and graphics rename retain typing");
}
