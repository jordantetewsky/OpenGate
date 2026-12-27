// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/clipcolorselector.h"
#include "assignmentdocumentfixture.h"
#include "../../../src/core/trackpadgesturemonitor.h"
#include "../workspace-callers/timelineviewportfixtures.h"

namespace OpenGateTest {
template<typename Check>
void clipColorSelectorChecks(Check check,const QString &directory) {
    Unbound::ColorPalette palette(directory+"/selector-palette.json");
    AssignmentDocumentFixture document(directory+"/selector-project.json");
    QGraphicsView view;view.setAttribute(Qt::WA_DontShowOnScreen);view.resize(800,400);
    QGraphicsScene scene;view.setScene(&scene);
    auto *first=new UiTiClipContainer;first->setProperty("fixtureNativeId","selector/first");
    auto *second=new UiTiClipContainer;second->setProperty("fixtureNativeId","selector/second");second->setPos(250,0);
    scene.addItem(first);scene.addItem(second);view.show();
    auto *adapter=Unbound::TimelineClipColorPreview::ensure(&view,&palette,&document);
    auto *bindings=Unbound::TimelineClipColorBindings::find(&view);
    const auto red=*palette.find("red"),green=palette.state().presets[1];
    first->setSelected(true);check(adapter->applySelected(red)==1,"selector fixture first original paint");
    first->setSelected(false);second->setSelected(true);check(adapter->applySelected(green)==1,"selector fixture second original paint");
    first->setSelected(true);TimelineViewportFixture::settle();
    const int before=document.history.index();
    const auto firstOriginal=document.read(first).bytes,secondOriginal=document.read(second).bytes;
    const auto path=directory+"/selector.json";
    Unbound::ClipColorSelector selector(&view,palette,path);
    auto paintIds=[&]{
        QSet<QString> ids;for(const auto &region:bindings->regions())if(region.style)ids.insert(region.style->id);
        return ids;
    };
    const QRect area(120,40,420,320);
    for (const auto &edge:{area.topLeft(),area.topRight(),area.bottomLeft(),area.bottomRight()})
        check(area.contains(Unbound::ClipColorPlacement::place(area,edge,{})),"picker stays inside all viewport edges");
    const QRegion selected(QRect(150,42,50,300));
    check(!selected.intersects(Unbound::ClipColorPlacement::place(area,area.topLeft(),selected)),
          "picker clears the selection when there is space");
    const QVector<Unbound::ClipFillRegion> edges{{QRectF(0,0,2,80),Qt::red},{QRectF(2,0,90,80),Qt::green}};
    check(Unbound::clipPrimitiveOwner(edges,QRectF(1,1,2,50))==1 &&
          Unbound::clipPrimitiveOwner(edges,QRectF(0,1,2,50))==0,"thin adjacent clip edges have one owner");
    check(selector.open(adapter),"selector opens on mixed selected native clips");
    selector.advance(1);TimelineViewportFixture::settle();
    check(paintIds().size()==1 && document.history.index()==before &&
        document.read(first).bytes==firstOriginal && document.read(second).bytes==secondOriginal,
        "mixed selection previews a single paint without writing either clip");
    selector.cancel();TimelineViewportFixture::settle();
    check(paintIds()==QSet<QString>{red.id,green.id},"cancel restores each original display paint");
    check(Unbound::ClipColorSelector::invokeHeld(Qt::Key_P,[&]{return selector.open(adapter);}),"held selector opens");
    selector.advance(1);selector.cancel();
    check(!Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && document.history.index()==before,
        "canceled key release cannot commit");
    check(Unbound::ClipColorSelector::invokeHeld(Qt::Key_P,[&]{return selector.open(adapter);}),"held selector reopens");
    selector.gestureMotion(2,false);
    selector.gestureMotion(0,true);
    check(Unbound::ClipColorSelector::active() && document.history.index()==before,
          "lifting fingers while holding the key keeps the picker open");
    const auto chosen=paintIds();
    check(Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && document.history.index()==before+1 &&
        chosen.size()==1 && bindings->presetId(first)==bindings->presetId(second),
        "held release commits both selected clips in a single host event");
    check(!Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && document.history.index()==before+1,
        "duplicate key release cannot write another event");
    document.history.undo();TimelineViewportFixture::settle();
    check(paintIds()==QSet<QString>{red.id,green.id},"one Undo restores mixed originals");
    auto reordered=palette.state();std::reverse(reordered.presets.begin(),reordered.presets.end());
    check(palette.replace(reordered).isEmpty(),"palette reorder saves");
    Unbound::ClipColorSelector reopened(&view,palette,path);
    check(reopened.open(adapter) && paintIds()==chosen,"remembered stable ID survives palette reordering");
    second->setSelected(false);TimelineViewportFixture::settle();
    check(!Unbound::ClipColorSelector::active(),"selection change cancels selector session");
    second->setSelected(true);
    Unbound::TrackpadGestureMonitor monitor(nullptr);
    monitor.setAttribute(Qt::WA_DontShowOnScreen);
    monitor.resize(440,270);
    monitor.show();
    TimelineViewportFixture::settle();
    const auto idle = monitor.grab().toImage();
    const QRect wheelArea(0,0,900,500);
    const auto near=Unbound::ClipColorPlacement::wheel(wheelArea,Unbound::MarkerLine::Playhead,{},240);
    assert(wheelArea.contains(near) && near.center().x()==240);
    assert(Unbound::ClipColorPlacement::wheel(wheelArea,Unbound::MarkerLine::Cursor,{400,200},{}).center()==QPoint(400,224));
    assert(Unbound::ClipColorPlacement::wheel(wheelArea,Unbound::MarkerLine::Cursor,{800,450},{}).contains({800,450}));
    assert(Unbound::ClipColorPlacement::wheel(wheelArea,Unbound::MarkerLine::Center,{800,450},{}).center()==wheelArea.center());
    Unbound::ClipColorSelector stock(&view,palette,directory+"/stock.json");
    auto *display=Unbound::ColorDisplaySettings::shared();
    check(display->setWheelInput(false,{false,false}).isEmpty(),"disable clip wheel flick for single notch checks");
    check(Unbound::ClipColorSelector::invokeHeld(Qt::Key_P,[&]{return stock.open(adapter);}),
          "open stock and custom palette with key held");
    const auto start = paintIds();
    const auto firstFrame = monitor.grab().toImage();
    check(firstFrame != idle && start == QSet<QString>{"resolve-stock-orange"},
          "monitor shows active picker and stock colors precede presets");
    auto wheel = [&](int direction) {
        QWheelEvent event(QPointF(80,80),QPointF(80,80),QPoint(0,20*direction),QPoint(0,120*direction),
                          Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false,Qt::MouseEventNotSynthesized);
        QApplication::sendEvent(view.viewport(),&event);
    };
    wheel(1);
    check(paintIds()==QSet<QString>{"resolve-stock-apricot"} && monitor.grab().toImage()!=firstFrame,
          "one notch moves one swatch despite a smaller pixel delta");
    wheel(-1);
    check(paintIds()==start,"one reverse notch returns to the first color");
    QWheelEvent momentum({80,80},{80,80},{0,32},{0,120},Qt::NoButton,Qt::NoModifier,
                         Qt::ScrollMomentum,false,Qt::MouseEventSynthesizedBySystem);
    QApplication::sendEvent(view.viewport(),&momentum);
    check(paintIds()==start,"clip wheel ignores momentum when Flick is off");
    QMouseEvent cancel(QEvent::MouseButtonPress,QPointF(5,5),Qt::RightButton,Qt::RightButton,Qt::NoModifier);
    QApplication::sendEvent(view.viewport(),&cancel);
    check(!Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && monitor.grab().toImage()==idle &&
          document.history.index()==before && paintIds()==QSet<QString>{red.id,green.id},
          "right click restores both paints and the prior monitor; release stays canceled");
    check(display->setWheelInput(false,{true,true}).isEmpty() && stock.open(adapter),"open reversed clip wheel");
    wheel(-1);
    check(stock.flickEnabled() && paintIds()==QSet<QString>{"resolve-stock-apricot"} &&
          !display->wheelInput(true).reversed,"reversed mouse direction is local to the clip wheel");
    QApplication::sendEvent(view.viewport(),&momentum);
    check(paintIds()!=QSet<QString>{"resolve-stock-apricot"},"trackpad momentum remains forward with reversed mouse");
    stock.cancel();
    check(display->setWheelInput(false,{}).isEmpty(),"restore clip wheel settings");
    check(Unbound::ClipColorSelector::invokeGesture([&]{return stock.open(adapter);}),"open via gesture");
    stock.gestureMotion(0,true);
    check(Unbound::ClipColorSelector::active() && document.history.index()==before,"opening lift does not apply");
    stock.gestureMotion(1,false);
    stock.gestureMotion(0,true);
    check(!Unbound::ClipColorSelector::active() && document.history.index()==before+1,
          "browsing lift commits the gesture selection once");
    document.history.undo();
    QFile::remove(directory+"/stock.json");
    Unbound::ClipColorSelector latched(&view,palette,directory+"/latched.json");
    check(latched.open(adapter),"open latched selector");
    QWidget *overlay = nullptr;
    for (auto *candidate : view.findChildren<QWidget *>("openGateClipColorSelector"))
        if (candidate->isVisible()) overlay = candidate;
    if (overlay && overlay->isVisible()) {
        overlay->grab();
        const QPointF point(overlay->width()/2+45,30);
        const QPoint global=overlay->mapToGlobal(point.toPoint());
        QMouseEvent click(QEvent::MouseButtonPress,view.viewport()->mapFromGlobal(global),global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(view.viewport(),&click);
        check(Unbound::ClipColorSelector::active() && document.history.index()==before &&
              paintIds()==QSet<QString>{"resolve-stock-apricot"},"single click jumps without committing");
        QMouseEvent apply(QEvent::MouseButtonDblClick,view.viewport()->mapFromGlobal(global),global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(view.viewport(),&apply);
        check(!Unbound::ClipColorSelector::active() && document.history.index()==before+1 &&
              !document.read(first).present && document.read(first).nativeColor=="ClipColorApricot" &&
              document.read(second).nativeColor=="ClipColorApricot","double click commits native stock color once");
        document.history.undo();
        TimelineViewportFixture::settle();
        check(paintIds()==QSet<QString>{red.id,green.id},"native stock Undo restores individual paints");
    } else check(false,"selector overlay visible");
    monitor.hide();
    Unbound::ClipColorAssignmentBackend::Selection audio;
    audio.surface=view.viewport();
    audio.records.append(document.read(first));
    bool valid=true;
    int changes=0, commits=0;
    audio.valid=[&]{return valid;};
    audio.preview=[&](const Unbound::ColorPreset *paint){changes+=paint ? 1 : -1;return true;};
    audio.apply=[&](const QByteArray &,const QString &,const QString &){++commits;return true;};
    check(latched.openDocument(audio) && changes==1,"native audio selection shows a temporary paint");
    valid=false;
    check(!latched.confirm() && commits==0 && changes==0,"a changed audio selection cancels preview");
    valid=true;
    check(latched.openDocument(audio),"audio selector reopens");
    latched.advance(1);
    check(latched.confirm() && commits==1,"audio selector commits once through the native adapter");
}
}
