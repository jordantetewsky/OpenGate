// SPDX-License-Identifier: MIT
#pragma once
#include "markermenuaction.h"
#include "../../../src/core/trackpadgesturemonitor.h"
#include "../../../src/core/nativepresetbindings.h"
#include "../../../src/platforms/macos/trackpadplaybacksession.h"
#include "../workspace-callers/nativepresetfixture.h"
#include <QEventLoop>
#include <QPushButton>
#include <cassert>

inline void markerHoldChecks(Unbound::KeyboardGestureInput &input, QWidget &main, QWidget &edit,
                             QWidget &canvas, const QString &directory) {
    using namespace Unbound;
    const auto preset=NativePresetBindings::decode("<Config><CustomKeyboardPreset>Active</CustomKeyboardPreset></Config>",
        nativePresetFixture({{"markAddMarkerBlue",{QKeySequence("M")}},
                             {"Viewer.Context_markerColorMint",{QKeySequence("M")}},
                             {"markAddMarkerRed",{QKeySequence("F6")}}}));
    assert(preset.present);
    QMenu menu(&main);
    QStringList delivered;
    for(const QString &name:{"Blue","Cyan","Red"}) {
        auto *action=new UiMenuItemAction(name,&menu);
        action->setObjectName(MarkerColorCommands::id(name));
        menu.addAction(action);
        QObject::connect(action,&QAction::triggered,[&,name]{delivered.append(name);});
    }
    ColorPalette palette(directory+"/Colors.json");
    ColorPreset gradient;
    gradient.id="gradient";
    gradient.name="Gradient";
    gradient.category="custom";
    gradient.stops={{"start",Qt::red,0,1},{"end",Qt::blue,1,1}};
    assert(palette.replace({{{"custom","Custom"}},{gradient}}).isEmpty());
    ClipColorSelector selector(&main,palette,directory+"/Selector.json");
    input.markers.picker=[&]{return &selector;};
    std::optional<ColorPreset> preview;
    input.markers.preview=[&](const auto &,const ColorPreset *paint) {
        if(paint)preview=*paint;
        else preview.reset();
    };
    input.markers.playing=TrackpadPlaybackSession::playing;
    input.markers.shortcut=[&](const QKeySequence &key, const QString &page){
        return MarkerColorCommands::shortcut(preset.owners.value(key.toString(QKeySequence::PortableText)),page);
    };
    ClipColorArc::Frame frame;
    ClipColorArc::observe([&](const auto &value){frame=value;});
    int jog=0;
    ClipColorSelector::setPhysicalJogPort({[]{return true;},[&]{return std::exchange(jog,0);},[]{}});
    const auto send=[](QWidget &target,QEvent::Type type,int key,bool repeat=false){
        QKeyEvent event(type,key,Qt::NoModifier,{},repeat);
        event.ignore();
        QApplication::sendEvent(&target,&event);
        return event.isAccepted();
    };
    const auto press=[&](QWidget &target,int key){
        assert(send(target,QEvent::ShortcutOverride,key));
        send(target,QEvent::KeyPress,key);
    };
    const auto hold=[&](QWidget &target,int key,bool monitorActive=false){
        press(target,key);
        send(target,QEvent::KeyPress,key,true);
        QEventLoop wait;
        QTimer::singleShot(200,&wait,&QEventLoop::quit);
        wait.exec();
        assert(selector.pickingMarker());
        if(monitorActive)return;
        assert(frame.active);
        assert(frame.swatches.size()>3 && frame.swatches[0].markerColor=="Blue");
    };
    canvas.setFocus();
    QApplication::processEvents();
    QPushButton play(&edit);
    play.setObjectName("btnTransportPlay");
    play.setCheckable(true);
    play.setChecked(true);
    play.show();
    assert(!send(canvas,QEvent::ShortcutOverride,Qt::Key_M));
    play.setChecked(false);
    press(canvas,Qt::Key_M);
    QEventLoop tapWait;
    QTimer::singleShot(70,&tapWait,&QEventLoop::quit);
    tapWait.exec();
    assert(delivered.isEmpty() && !frame.active);
    send(canvas,QEvent::KeyRelease,Qt::Key_M);
    assert(delivered==QStringList{"Blue"});
    hold(canvas,Qt::Key_M);
    assert(frame.swatches.last().paint==gradient);
    QWheelEvent wheel({20,20},{20,20},{},{0,120},Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
    QApplication::sendEvent(&canvas,&wheel);
    assert(frame.index==1 && delivered.size()==1);
    send(canvas,QEvent::KeyRelease,Qt::Key_M,true);
    assert(frame.active);
    send(canvas,QEvent::KeyRelease,Qt::Key_M);
    assert(!frame.active && delivered.size()==2 && delivered.last()=="Cyan");
    auto *display=ColorDisplaySettings::shared();
    assert(display->setWheelInput(true,{true,true}).isEmpty());
    hold(canvas,Qt::Key_M);
    assert(selector.flickEnabled() && !display->wheelInput(false).reversed);
    const int start=frame.index;
    const int count=frame.swatches.size();
    auto scroll=[&](Qt::ScrollPhase phase,Qt::MouseEventSource source) {
        QWheelEvent event({20,20},{20,20},{0,32},{0,120},Qt::NoButton,Qt::NoModifier,phase,false,source);
        QApplication::sendEvent(&canvas,&event);
    };
    scroll(Qt::NoScrollPhase,Qt::MouseEventNotSynthesized);
    assert(frame.index==(start+count-1)%count);
    scroll(Qt::NoScrollPhase,Qt::MouseEventNotSynthesized);
    assert(frame.index==(start+count-3)%count);
    scroll(Qt::ScrollMomentum,Qt::MouseEventSynthesizedBySystem);
    assert(frame.index==(start+count-2)%count);
    selector.cancel();
    send(canvas,QEvent::KeyRelease,Qt::Key_M);
    assert(display->setWheelInput(true,{}).isEmpty());
    hold(canvas,Qt::Key_F6);
    assert(frame.swatches[frame.index].markerColor=="Red");
    send(canvas,QEvent::KeyPress,Qt::Key_Escape);
    send(canvas,QEvent::KeyRelease,Qt::Key_F6);
    assert(!frame.active && delivered.size()==2);
    assert(MarkerColorCommands::shortcut({"Viewer.Context_markerColorBlue"},"edit",QKeySequence("M"))=="markAddMarkerBlue");
    assert(MarkerColorCommands::shortcut({"Viewer.Context_markerColorBlue","editUndo"},"edit",QKeySequence("M")).isEmpty());
    assert(MarkerColorCommands::shortcut({"OpenGate - Add-Edit Marker Color"},"edit")=="marker-color.selector");
    assert(input.markers.available());
    input.markers.currentPaint=[gradient](QWidget *){return gradient;};
    input.markers.openSelector();
    assert(selector.pickingMarker());
    assert(frame.swatches[frame.index].paint==gradient);
    selector.cancel();
    input.markers.currentPaint={};
    input.nativeSpeedEditorActions=[] {return QJsonObject{{"P","clip-color-selector"}};};
    input.invokeNativeSpeedEditorAction=[](QString){return true;};
    input.invokeClipColorSelector=[&](int key){
        return ClipColorSelector::invokeHeld(key,[&]{return input.markers.openSelector();});
    };
    input.refresh();
    press(canvas,Qt::Key_P);
    assert(frame.active);
    const int initial=frame.index;
    jog=1;
    send(canvas,QEvent::KeyRelease,Qt::Key_P,true);
    assert(frame.active && delivered.size()==2);
    send(canvas,QEvent::KeyRelease,Qt::Key_P);
    assert(!frame.active && delivered.size()==3 && frame.index==(initial+1)%frame.swatches.size());
    const auto keyboardChoice=delivered.takeLast();
    input.nativeSpeedEditorActions={};
    input.invokeNativeSpeedEditorAction={};
    input.invokeClipColorSelector={};
    input.refresh();
    input.markers.currentPaint=[&](QWidget *){return std::optional<ColorPreset>(frame.swatches[initial].paint);};
    assert(ClipColorSelector::invokeDeviceWheel([&]{return input.markers.openSelector();}));
    input.markers.currentPaint={};
    auto device=selector.deviceInput();
    const auto beforeRelease=delivered.size();
    assert(device && device(1,false) && delivered.size()==beforeRelease);
    const auto choice=frame.swatches[frame.index].markerColor;
    assert(device(0,true) && !device(0,true) && delivered.size()==beforeRelease+1 && delivered.last()==choice &&
           choice==keyboardChoice);
    delivered.removeLast();
    for(const QString &label:{"Viewer.Context_markerColorBlue","OpenGate - Add-Edit Marker Color"}) {
        input.markers.shortcut=[label](const QKeySequence &key,const QString &page) {
            return key==QKeySequence("M")?MarkerColorCommands::shortcut({label},page,key):QString();
        };
        hold(canvas,Qt::Key_M);
        selector.advance(-1);
        assert(frame.swatches[frame.index].paint==gradient);
        assert(preview && *preview==gradient);
        send(canvas,QEvent::KeyPress,Qt::Key_Escape);
        assert(!preview);
        send(canvas,QEvent::KeyRelease,Qt::Key_M);
        assert(!frame.active && delivered.size()==2);
    }
    input.markers.shortcut=[&](const QKeySequence &key,const QString &page) {
        return MarkerColorCommands::shortcut(preset.owners.value(key.toString(QKeySequence::PortableText)),page);
    };
    {
        QGraphicsScene scene;
        auto *view=new QGraphicsView(&scene);
        view->setObjectName("m_TiTimelineView");
        TimelineContentViewport host(view,&canvas);
        host.setGeometry(canvas.rect());
        host.show();
        TrackpadGestureMonitor monitor(nullptr);
        monitor.setAttribute(Qt::WA_DontShowOnScreen);
        monitor.resize(440,270);
        monitor.show();
        view->setFocus();
        QApplication::processEvents();
        const auto idle=monitor.grab().toImage();
        input.markers.playhead=[](QWidget *surface){return surface->width()/4;};
        hold(*view,Qt::Key_M,true);
        auto *wheel=host.presentation()->findChild<QWidget *>("openGateMarkerColorSelector");
        assert(wheel && wheel->isVisible() && !wheel->geometry().isEmpty());
        assert(host.presentation()->rect().contains(wheel->geometry()));
        assert(host.presentation()->childAt(wheel->geometry().center())==wheel);
        const auto first=monitor.grab().toImage();
        assert(first!=idle);
        selector.advance(1);
        assert(monitor.grab().toImage()!=first);
        send(*view,QEvent::KeyPress,Qt::Key_Escape);
        assert(monitor.grab().toImage()==idle);
        send(*view,QEvent::KeyRelease,Qt::Key_M);
        assert(!selector.pickingMarker() && delivered.size()==2);
        input.markers.playhead={};
        monitor.hide();
        ClipColorArc::observe([&](const auto &value){frame=value;});
    }
    edit.hide();
    QWidget audio(&main);
    audio.setObjectName("WStackPage_Audio");
    audio.setGeometry(main.rect());
    QWidget timeline(&audio);
    timeline.setObjectName("FL Timeline");
    timeline.setGeometry(audio.rect());
    timeline.setFocusPolicy(Qt::StrongFocus);
    audio.show();
    timeline.setFocus();
    QApplication::processEvents();
    hold(timeline,Qt::Key_M);
    jog=2;
    send(timeline,QEvent::KeyRelease,Qt::Key_M);
    assert(delivered.size()==3 && delivered.last()=="Red");
    hold(timeline,Qt::Key_M);
    selector.advance(3);
    const auto match=frame.swatches[frame.index].markerColor;
    assert(!match.isEmpty());
    send(timeline,QEvent::KeyRelease,Qt::Key_M);
    assert(delivered.size()==4 && delivered.last()==match);
    assert(!send(timeline,QEvent::ShortcutOverride,Qt::Key_X));
    audio.hide();
    edit.show();
    QWidget viewer(&edit);
    viewer.setObjectName("widgetEditTimelinePlayer");
    viewer.setFocusPolicy(Qt::StrongFocus);
    viewer.show();
    viewer.setFocus();
    QApplication::processEvents();
    assert(!send(viewer,QEvent::ShortcutOverride,Qt::Key_M));
    assert(MarkerColorCommands::shortcut({"markAddMarkerBlue","EditTimeline.other"},"edit").isEmpty());
    ClipColorSelector::setPhysicalJogPort({});
    ClipColorArc::observe({});
    input.markers.picker={};
    input.markers.preview={};
    input.markers.shortcut={};
    input.markers.playing={};
    std::puts("PASS: native marker shortcut, held arc, wheel, jog, cancellation, Edit and Fairlight");
}
