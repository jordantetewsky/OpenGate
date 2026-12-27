// SPDX-License-Identifier: MIT
#include "../../../src/core/trackpadgesturesession.h"
#include "../../../src/core/trackpadphysics.h"
#include "../../../src/platforms/macos/trackpadmoveselection.h"
#include "../../core/workspace-callers/timelineviewportfixtures.h"
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;
using namespace OpenGateTest;

// The Resolve operation consumes frame steps rather than display pixels.
// Replay the same contact stream at different timeline scales, and feed
// the resulting frame positions to the production viewport-follow adapter.
struct PageJump : QObject {
    int left=0,right=0;
    bool eventFilter(QObject *,QEvent *event) override {
        if(event->type()!=QEvent::Wheel)return false;
        const auto pixels=static_cast<QWheelEvent *>(event)->pixelDelta();
        assert(pixels.y()==0 && pixels.x()!=0);
        if(pixels.x()<0)++right;
        else ++left;
        event->accept();
        return true;
    }
};

static QJsonObject profile() {
    QJsonObject bindings;
    for(const auto &direction:QStringList{"left","right","clockwise","counterclockwise"}) {
        TrackpadGestureBindings::assign(bindings,4,"edit:timeline:default",direction,{{"type","move-clips"}});
        TrackpadGestureBindings::assign(bindings,4,"edit:timeline:shift",direction,{{"type","none"}});
    }
    return bindings;
}

static QVector<int> replay(bool turn,double zoom) {
    TimelineViewportFixture fixture;
    auto *root=fixture.view;
    auto *tracks=qobject_cast<QGraphicsView *>(root->tracksProxy->widget());
    auto *clip=new UiTiClipContainer;
    clip->bounds={0,0,80,50};
    root->tracksScene->addItem(clip);
    clip->setSelected(true);
    const int width=tracks->viewport()->width();
    const auto origin=width-90;
    clip->setPos(origin,80);
    PageJump pages;
    root->viewport()->installEventFilter(&pages);
    TrackpadMoveSelection selection;
    selection.configureFollow(ClipMoveFollow::PageJump);
    selection.capture(TimelineClipSelection::selected(root));
    const auto bindings=profile();
    TrackpadGestureSession session;
    session.begin(bindings,4,"edit:timeline:selected","selected",TrackpadGestureSession::Route::None,true,Qt::Key_Shift);
    TrackpadPhysics::Settings settings;
    settings.four=TrackpadPhysics::Mode::Combined;
    settings.fourLockAxis=settings.fourVertical=true;
    TrackpadPhysics physics(settings);
    QVector<int> output;
    int position=0;
    for(int i=0;i<=80;++i) {
        const int step=i<=40?i:80-i;
        const double angle=-step*.1;
        const double x=turn?.5+.1*std::cos(angle):.25+step*.01;
        const double y=turn?.5+.1*std::sin(angle):.5;
        const int delta=physics.sample({1.+i*.01,x,y,4,42});
        output.append(delta);
        if(!delta)continue;
        const bool rotary=physics.axis()==TrackpadPhysics::Axis::Circular;
        const QString gesture=rotary?(delta>0?"clockwise":"counterclockwise"):(delta>0?"right":"left");
        const auto route=session.resolve(gesture,1.+i*.01);
        assert(route.kind==TrackpadGestureSession::Route::MoveClips);
        const auto drag=session.drag(bindings,route,gesture,Qt::Key_Shift,false,false);
        assert(drag && drag->nativeHorizontal);
        position+=delta;
        clip->setX(origin+position*zoom);
        selection.reveal(delta);
    }
    std::printf("%s %.2f px/frame, displacement %d, page jumps right %d left %d\n",turn?"turn":"swipe",zoom,position,pages.right,pages.left);
    assert(pages.right>=1);
    assert(std::any_of(output.begin()+41,output.end(),[](int delta){return delta<0;}));
    assert(std::any_of(output.begin(),output.begin()+41,[](int delta){return delta>0;}));
    selection.clear();
    return output;
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir temp;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temp.path().toUtf8());
    // Per-sample frame steps captured from 1b563f57, before the held
    // Shift fallback changed the horizontal route. Include the zeros
    // around reversal so a new stall cannot pass on final position alone.
    const QVector<int> swipe{
        0,1,1,2,2,2,1,2,2,2,
        2,1,2,2,2,2,2,1,2,2,
        2,2,1,2,2,2,2,1,2,2,
        2,2,1,2,2,2,1,2,2,2,
        2,-1,-2,-2,-2,-2,-1,-2,-2,-2,
        -1,-2,-2,-2,-2,-2,-1,-2,-2,-2,
        -2,-1,-2,-2,-2,-2,-1,-2,-2,-2,
        -2,-1,-2,-2,-2,-2,-1,-2,-2,-2,
        -2
    };
    const QVector<int> turn{
        0,0,-1,-1,-2,-2,-1,-2,-1,-1,
        -1,-1,-1,0,0,0,0,0,0,0,
        0,1,1,1,1,2,1,2,2,1,
        2,2,2,1,2,2,2,1,2,1,
        1,-1,-1,-2,-1,-2,-2,-1,-2,-2,
        -2,-1,-2,-2,-1,-2,-1,-2,-1,-1,
        0,-1,0,0,0,0,0,0,0,1,
        0,1,2,1,1,2,2,1,2,2,
        2
    };
    for(double zoom:{.125,1.,8.}) {
        assert(replay(false,zoom)==swipe);
        assert(replay(true,zoom)==turn);
    }
    std::puts("PASS: horizontal frame cadence, reversal and page follow at three zoom levels.");
}
