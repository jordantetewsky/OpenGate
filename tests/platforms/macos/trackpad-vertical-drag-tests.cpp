// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/trackpadmousedrag.h"
#include "../../../src/core/trackpadclipdragassignment.h"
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
    for(const auto &direction:QStringList{"clockwise","counterclockwise"})
        TrackpadGestureBindings::assign(bindings,4,"edit:timeline:default",direction,{{"type","move-clips"}});
    TrackpadGestureBindings::assignPair(bindings,4,"edit:timeline:shift","left",{{"type","vertical-drag-down"}});
    TrackpadGestureBindings::assignPair(bindings,4,"edit:timeline:shift","right",{{"type","vertical-drag-up"}});
    TrackpadGestureBindings::assign(bindings,4,"edit:timeline:default","down",{{"type","audio-level"}});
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
    QKeyEvent shift(QEvent::KeyPress,Qt::Key_Shift,Qt::ShiftModifier);
    QKeyEvent release(QEvent::KeyRelease,Qt::Key_Shift,Qt::NoModifier);
    QJsonObject saved=bindings;
    const QStringList directions{"right","left","clockwise","counterclockwise"};
    for(const auto &gesture:directions) {
        TrackpadGestureBindings::assign(saved,4,"edit:timeline:default",gesture,{{"type","move-clips"}});
        TrackpadGestureBindings::assign(saved,4,"edit:timeline:shift",gesture,{{"type","none"}});
    }
    for(const auto &gesture:directions) {
        session.begin(saved,4,scope,"selected",TrackpadGestureSession::Route::None,true,Qt::Key_Shift);
        const auto route=session.resolve(gesture,1.);
        assert(route.kind==TrackpadGestureSession::Route::VerticalDrag);
        const auto plan=session.drag(saved,route,gesture,Qt::Key_Shift,false,false);
        assert(plan && plan->conversion==1 && plan->key==Qt::Key_Shift);
        assert(plan->returnToNative);
        assert(session.releaseToHorizontal(saved,Qt::Key_Shift,gesture));
        session.begin(saved,4,"edit:timeline:audio","audio",TrackpadGestureSession::Route::None,true,Qt::Key_Shift);
        const auto base=session.resolve(gesture,1.);
        assert(base.kind==TrackpadGestureSession::Route::MoveClips);
        const auto horizontal=session.drag(saved,base,gesture,Qt::Key_Shift,false,false);
        assert(horizontal && horizontal->mode==TrackpadDragMotion::Mode::Switchable);
        assert(horizontal->nativeHorizontal);
        const auto portable=session.drag(saved,base,gesture,Qt::Key_Shift,false,true);
        assert(portable && !portable->nativeHorizontal);
        assert(session.dragConversion(saved,Qt::Key_Shift,gesture)==1);
    }
    session.begin(saved,4,scope,"selected",TrackpadGestureSession::Route::None,true,Qt::Key_Alt);
    assert(session.resolve("right",1.).kind!=TrackpadGestureSession::Route::VerticalDrag);
    TrackpadGestureBindings::assignPair(saved,4,"edit:timeline:shift","right",{{"type","audio-level"}});
    session.begin(saved,4,scope,"selected",TrackpadGestureSession::Route::None,true,Qt::Key_Shift);
    assert(session.resolve("right",1.).kind!=TrackpadGestureSession::Route::VerticalDrag);
    for(const auto &gesture:QStringList{"right","left","clockwise","counterclockwise"}) {
        session.begin(bindings,4,scope,"selected",TrackpadGestureSession::Route::None,true);
        const auto route=session.resolve(gesture,1.);
        assert(route.kind==TrackpadGestureSession::Route::VerticalDrag);
        const int delta=TrackpadGestureBindings::horizontalDirection(gesture)=="right"?1:-1;
        const int direction=-delta*route.horizontalToVertical;
        const auto selection=TimelineClipSelection::selected(view);
        const auto start=TrackpadClipDragTarget::selectedStart(surface,pointer,selection,direction);
        assert(start.surface==surface && start.destination.x()==start.global.x());
        const auto before=clip->pos();
        const auto plan=session.drag(bindings,route,gesture,Qt::Key_Shift,false,false);
        assert(plan && plan->mode==TrackpadDragMotion::Mode::Vertical && plan->key==Qt::Key_Shift);
        assert(drag.beginMapped(surface,pointer,selection,plan->conversion,delta,plan->key).isEmpty());
        drag.sample(.001*delta,0,delta,gesture.endsWith("wise"),180);
        drag.finish();
        assert(drag.handleKey(release));
        TimelineViewportFixture::settle();
        assert(clip->pos().x()==before.x());
        assert(qAbs(clip->pos().y()-before.y()-direction*70)<2);
        assert(clip->isSelected() && !drag.active());
    }
    assert(clip->presses==4 && clip->moves==4 && clip->releases==4);
    // The dial lands on the adjacent row once. Further steps match the
    // four-finger rotation at the same sensitivity, including on reversal.
    const auto original=clip->pos();
    for(double sensitivity:{180.,360.}) {
        assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
        const auto landing=clip->pos();
        assert(qAbs(landing.y()-original.y()+70)<2);
        assert(drag.moveDial(6,sensitivity));
        const auto dial=clip->pos();
        assert(dial.x()==original.x() && dial.y()>landing.y() && dial.y()<original.y());
        assert(drag.moveDial(-6,sensitivity));
        assert(qAbs(clip->pos().y()-landing.y())<2);
        assert(drag.finish().isEmpty());
        clip->setPos(original);
        assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
        drag.sample(0,0,1,true,sensitivity);
        // The finger has to catch up to the first landing before its
        // subsequent rotation can be compared with dial travel.
        const double catchUp=2.*(scaled?140.:70.)/surface->window()->screen()->geometry().height();
        drag.sample(catchUp,0,1,false,sensitivity);
        assert(drag.flush(true).isEmpty());
        assert(qAbs(clip->pos().y()-landing.y())<2);
        drag.sample(0,0,-6,true,sensitivity);
        assert(drag.flush(true).isEmpty());
        assert(qAbs(clip->pos().y()-dial.y())<2);
        assert(drag.finish().isEmpty());
        clip->setPos(original);
    }
    // Start midway through a scrollable video section, cross the top of
    // the visible rows and reverse without releasing the native grab.
    auto *section=qobject_cast<QGraphicsView *>(view->tracksProxy->widget());
    section->setSceneRect(0,0,4000,1400);
    section->verticalScrollBar()->setValue(400);
    clip->setPos(20,475);
    TimelineViewportFixture::settle();
    const auto initial=section->verticalScrollBar()->value();
    const auto heldPresses=clip->presses,heldReleases=clip->releases;
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
    drag.sample(.001,0,1,false,180);
    const auto step=(scaled?160.:80.)/surface->window()->screen()->geometry().height();
    for(int i=0;i<6;++i) {
        drag.sample(step,0,1,false,180);
        assert(drag.flush(true).isEmpty() && drag.active());
    }
    assert(section->verticalScrollBar()->value()<initial && clip->pos().y()<310);
    const auto upper=clip->pos();
    drag.sample(-step,0,-1,false,180);
    assert(drag.flush(true).isEmpty() && clip->pos().y()>upper.y());
    assert(drag.finish().isEmpty());
    assert(clip->presses==heldPresses+1 && clip->releases==heldReleases+1);
    section->setSceneRect(0,0,4000,400);
    section->verticalScrollBar()->setValue(0);
    TimelineViewportFixture::settle();
    clip->setPos(20,5);
    const auto edge=TrackpadClipDragTarget::selectedStart(surface,pointer,TimelineClipSelection::selected(view),-1);
    assert(edge.destination.isNull() && !drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
    clip->setPos(20,75);
    const auto before=clip->pos();
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1).isEmpty());
    drag.sample(.001,0,1,false,180);
    const double distance=(scaled?320.:160.)/surface->window()->screen()->geometry().height();
    assert(qAbs(drag.sample(distance,0,1,false,180).y()+(scaled?160.:80.))<1);
    drag.flush(true);
    assert(drag.active() && clip->pos().y()<before.y()-70);
    drag.sample(-distance,0,-1,false,180);
    drag.finish();
    assert(clip->pos()==before && !drag.active());
    const int presses=clip->presses,releases=clip->releases;
    auto *overlay=view->tracksScene->addRect(0,0,400,300);
    overlay->setZValue(2000);
    const auto covered=TimelineClipSelection::selected(view);
    assert(drag.beginMapped(surface,pointer,covered,1,1).isEmpty());
    assert(drag.finish().isEmpty() && clip->pos().y()<before.y());
    clip->setPos(before);
    overlay->setFlag(QGraphicsItem::ItemIsMovable);
    assert(!drag.beginMapped(surface,pointer,covered,1,1).isEmpty());
    assert(!drag.active() && clip->pos()==before && !view->tracksScene->mouseGrabberItem());
    overlay->setAcceptedMouseButtons(Qt::NoButton);
    assert(TrackpadClipDragTarget::selectedStart(surface,pointer,TimelineClipSelection::selected(view)).surface==surface);
    delete overlay;
    session.begin(bindings,4,"edit:timeline:selected","selected",TrackpadGestureSession::Route::None,true);
    const auto action=session.resolve("right",1.);
    const auto plan=session.drag(bindings,action,"right",Qt::Key_Shift,false,false);
    assert(plan && plan->mode==TrackpadDragMotion::Mode::Switchable && plan->conversion==1);
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),plan->conversion,1,plan->key,true).isEmpty());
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
    assert(clip->presses==presses+2 && clip->releases==releases+2);
    clip->setPos(before);
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),1,1,Qt::Key_Shift).isEmpty());
    assert(drag.vertical() && drag.handleKey(release) && !drag.vertical());
    drag.sample(-.01,0,-1,false,180);
    assert(drag.flush(true).isEmpty() && clip->pos().x()<before.x());
    drag.finish();
    // The recording used an independent audio clip on A1. Its screen-down
    // move must land on A2, even when the waveform is partially scrolled.
    auto *tracks=qobject_cast<QGraphicsView *>(view->tracksProxy->widget());
    tracks->setObjectName("AudioTracksView");
    view->controlsProxy->widget()->setObjectName("AudioTrackControlsView");
    clip->setPos(20,5);
    tracks->horizontalScrollBar()->setValue(40);
    TimelineViewportFixture::settle();
    session.begin(bindings,4,"edit:timeline:shift+audio","audio",TrackpadGestureSession::Route::None,true);
    const auto audio=session.drag(bindings,session.resolve("left",1.),"left",Qt::Key_Shift,false,false);
    assert(audio && audio->key==Qt::Key_Shift);
    const auto beforeAudio=clip->pos();
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),audio->conversion,-1,audio->key).isEmpty());
    assert(drag.finish().isEmpty());
    assert(clip->pos().x()==beforeAudio.x() && qAbs(clip->pos().y()-beforeAudio.y()-70)<2);
    assert(session.resolve("down",1.).kind==TrackpadGestureSession::Route::AudioLevel);
    // The shortcut writes a different horizontal command. Exercise it on the
    // same selected clip and switch axes without another mouse press.
    TrackpadClipDragAssignment(4,"default",Qt::Key_Shift).apply(bindings,false);
    session.begin(bindings,4,"edit:timeline:audio","audio",TrackpadGestureSession::Route::None,true);
    const auto shortcut=session.resolve("clockwise",1.);
    assert(shortcut.kind==TrackpadGestureSession::Route::ClipDrag);
    const auto paired=session.drag(bindings,shortcut,"clockwise",Qt::Key_Shift,false,false);
    assert(paired && paired->mode==TrackpadDragMotion::Mode::Switchable && paired->conversion==1);
    assert(!paired->nativeHorizontal);
    const int beforePresses=clip->presses,beforeReleases=clip->releases;
    const auto beforeShortcut=clip->pos();
    assert(drag.beginMapped(surface,pointer,TimelineClipSelection::selected(view),paired->conversion,1,paired->key,true).isEmpty());
    drag.sample(0,0,2,true,180);
    assert(drag.flush(true).isEmpty() && clip->pos().x()>beforeShortcut.x());
    assert(drag.handleKey(shift));
    drag.sample(0,0,20,true,180);
    assert(drag.flush(true).isEmpty() && clip->pos().y()<beforeShortcut.y());
    assert(drag.handleKey(release));
    drag.sample(0,0,-2,true,180);
    assert(drag.finish().isEmpty() && clip->pos().x()==beforeShortcut.x());
    assert(clip->presses==beforePresses+1 && clip->releases==beforeReleases+1);
    std::printf("PASS: Shift + four fingers, up/down swipes and turns, %s, actual clip position and release.\n",
                scaled?"scaled OpenGate":"Original Edit");
}

int main(int argc,char **argv) {
    using Contact=TrackpadDragMotion::Contact;
    Contact hand;
    hand.begin(4,123);
    assert(hand.sample(3,4,12,1)==Contact::Result::Pause);
    assert(hand.sample(4,4,123,1.04)==Contact::Result::Resume);
    assert(hand.sample(4,4,123,1.05)==Contact::Result::Continue);
    assert(hand.sample(0,0,0,1.06)==Contact::Result::Finish);
    assert(hand.sample(3,3,12,1.07)==Contact::Result::Finish);
    assert(hand.sample(3,4,12,1.10)==Contact::Result::Pause);
    assert(hand.sample(4,4,123,1.19)==Contact::Result::Finish);
    QApplication app(argc,argv);
    QTemporaryDir temp;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temp.path().toUtf8());
    run(false);
    run(true);
}
