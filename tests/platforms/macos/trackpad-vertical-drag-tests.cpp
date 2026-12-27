// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/trackpadmousedrag.h"
#include "../../../src/core/trackpadgesturesession.h"
#include "../../core/workspace-callers/timelineviewportfixtures.h"
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;
using namespace OpenGateTest;

class MovableClip : public UiTiClipContainer {
public:
    int presses=0,moves=0,releases=0;
    MovableClip() {
        bounds={0,0,100,60};
        setPos(20,75);
        setZValue(20);
        setFlag(ItemIsMovable);
    }
protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        ++presses;
        QGraphicsObject::mousePressEvent(event);
    }
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override {
        ++moves;
        QGraphicsObject::mouseMoveEvent(event);
    }
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override {
        ++releases;
        QGraphicsObject::mouseReleaseEvent(event);
    }
};

static void run(bool scaled) {
    TimelineViewportFixture fixture;
    QApplication::setActiveWindow(&fixture.timeline);
    auto *view=fixture.view;
    QWidget *surface=view->viewport();
    if(scaled) {
        auto *host=new TimelineContentViewport(view,&fixture.timeline);
        fixture.layout->addWidget(host);
        host->show();
        host->configure(2.,160,0,true);
        surface=host->presentation();
    }
    auto *clip=new MovableClip;
    view->tracksScene->addItem(clip);
    clip->setSelected(true);
    auto *playhead=view->tracksScene->addRect(68,0,4,400);
    playhead->setZValue(1000);
    TimelineViewportFixture::settle();
    QJsonObject bindings;
    const QString scope="edit:timeline:shift+selected";
    TrackpadGestureBindings::assignPair(bindings,4,scope,"left",{{"type","vertical-drag-down"}});
    TrackpadGestureBindings::assignPair(bindings,4,scope,"right",{{"type","vertical-drag-up"}});
    TrackpadGestureSession session;
    TrackpadMouseDrag drag;
    const auto pointer=surface->mapToGlobal({surface->width()-40,20});
    const auto originalName=fixture.timeline.objectName();
    fixture.timeline.setObjectName("frameTimelineTracksContainer");
    const auto selected=TimelineClipSelection::selected(view);
    fixture.timeline.setObjectName("frameConformTimelines");
    assert(TrackpadClipDragTarget::selectedStart(&fixture.timeline,pointer,selected).surface==surface);
    fixture.timeline.setObjectName("frameTimelineTracksContainer");
    assert(TrackpadClipDragTarget::selectedStart(&fixture.timeline,pointer,selected).surface==surface);
    QWidget unrelated;
    unrelated.setObjectName("frameTimelineTracksContainer");
    assert(!TrackpadClipDragTarget::selectedStart(&unrelated,pointer,selected).surface);
    fixture.timeline.setObjectName(originalName);
    for(const auto &gesture:QStringList{"right","left","clockwise","counterclockwise"}) {
        session.begin(bindings,4,scope,"selected");
        const auto route=session.resolve(gesture,1.);
        assert(route.kind==TrackpadGestureSession::Route::VerticalDrag);
        const int delta=TrackpadGestureBindings::horizontalDirection(gesture)=="right"?1:-1;
        const int direction=-delta*route.horizontalToVertical;
        const auto selection=TimelineClipSelection::selected(view);
        const auto start=TrackpadClipDragTarget::selectedStart(surface,pointer,selection,direction);
        assert(start.surface==surface && start.destination.x()==start.global.x());
        const auto before=clip->pos();
        assert(drag.beginMapped(surface,pointer,selection,route.horizontalToVertical,delta).isEmpty());
        drag.sample(.001*delta,0,delta,gesture.endsWith("wise"),180);
        drag.finish();
        TimelineViewportFixture::settle();
        assert(clip->pos().x()==before.x());
        assert(qAbs(clip->pos().y()-before.y()-direction*70)<2);
        assert(clip->isSelected() && !drag.active());
    }
    assert(clip->presses==4 && clip->moves==4 && clip->releases==4);
    clip->setPos(20,5);
    const auto edge=TrackpadClipDragTarget::selectedStart(surface,pointer,TimelineClipSelection::selected(view),-1);
    assert(edge.destination.isNull() && !drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
    clip->setPos(20,75);
    const auto before=clip->pos();
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
    drag.sample(.001,0,1,false,180);
    const double distance=(scaled?160.:80.)/surface->window()->screen()->geometry().height();
    drag.sample(distance,0,1,false,180);
    drag.flush(true);
    assert(drag.active() && clip->pos().y()<before.y()-70);
    drag.sample(-distance,0,-1,false,180);
    drag.finish();
    assert(clip->pos()==before && !drag.active());
    const int presses=clip->presses,releases=clip->releases;
    auto *overlay=view->tracksScene->addRect(0,0,400,300);
    overlay->setZValue(2000);
    assert(TrackpadClipDragTarget::selectedStart(surface,pointer,TimelineClipSelection::selected(view)).surface==surface);
    overlay->setAcceptedMouseButtons(Qt::NoButton);
    assert(TrackpadClipDragTarget::selectedStart(surface,pointer,TimelineClipSelection::selected(view)).surface==surface);
    delete overlay;
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1,Qt::Key_Shift,true).isEmpty());
    QKeyEvent shift(QEvent::KeyPress,Qt::Key_Shift,Qt::ShiftModifier);
    QKeyEvent release(QEvent::KeyRelease,Qt::Key_Shift,Qt::NoModifier);
    assert(!drag.vertical());
    drag.sample(.01,0,1,false,180);
    assert(drag.flush(true).isEmpty() && clip->pos().x()>before.x());
    drag.sample(-.01,0,-1,false,180);
    assert(drag.flush(true).isEmpty() && clip->pos()==before);
    assert(drag.handleKey(shift) && drag.vertical());
    drag.sample(distance,0,1,false,180);
    drag.flush(true);
    assert(clip->pos().y()<before.y()-70);
    assert(drag.handleKey(release) && !drag.vertical());
    drag.sample(.01,0,1,false,180);
    drag.flush(true);
    assert(clip->pos().x()>before.x());
    assert(drag.handleKey(shift));
    drag.sample(0,0,-20,true,180);
    drag.finish();
    assert(clip->presses==presses+1 && clip->releases==releases+1);
    clip->setPos(before);
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1,Qt::Key_Shift).isEmpty());
    assert(drag.vertical() && drag.handleKey(release) && !drag.vertical());
    drag.sample(-.01,0,-1,false,180);
    assert(drag.flush(true).isEmpty() && clip->pos().x()<before.x());
    drag.finish();
    std::printf("PASS: Shift + four fingers, up/down swipes and turns, %s, actual clip position and release.\n",
                scaled?"scaled OpenGate":"Original Edit");
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir temp;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temp.path().toUtf8());
    run(false);
    run(true);
}
