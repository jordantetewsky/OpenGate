// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/trackpadplaybacksession.h"
#include <QPushButton>
#include <QVBoxLayout>
#include <QEventLoop>
#include <QTimer>
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv);QWidget player;player.setObjectName("widgetEditTimelinePlayer");player.setAttribute(Qt::WA_DontShowOnScreen);
    auto *layout=new QVBoxLayout(&player);
    auto *forward=new QPushButton("Play",&player);forward->setObjectName("btnTransportPlay");forward->setCheckable(true);layout->addWidget(forward);
    auto *reverse=new QPushButton("Reverse",&player);reverse->setObjectName("btnTransportReversePlay");reverse->setCheckable(true);layout->addWidget(reverse);
    auto *stop=new QPushButton("Stop",&player);stop->setObjectName("btnTransportStop");layout->addWidget(stop);
    int stops=0,plays=0,reversePlays=0;
    QObject::connect(stop,&QPushButton::clicked,&player,[&]{++stops;forward->setChecked(false);reverse->setChecked(false);});
    QObject::connect(forward,&QPushButton::clicked,&player,[&]{++plays;reverse->setChecked(false);});
    QObject::connect(reverse,&QPushButton::clicked,&player,[&]{++reversePlays;forward->setChecked(false);});
    player.show();app.processEvents();Unbound::TrackpadPlaybackSession session(nullptr);session.bind(&player);
    session.begin();session.finish(true);app.processEvents();assert(stops==0 && plays==0 && reversePlays==0);
    forward->setChecked(true);session.begin();assert(stops==1 && !forward->isChecked());session.finish(true);app.processEvents();assert(plays==1 && forward->isChecked());
    forward->setChecked(false);reverse->setChecked(true);session.begin();assert(stops==2 && !reverse->isChecked());session.finish(true);app.processEvents();assert(reversePlays==1 && reverse->isChecked());
    session.begin();assert(stops==3);stop->click();session.finish(true);app.processEvents();assert(reversePlays==1 && !reverse->isChecked());
    forward->setChecked(true);session.begin();session.cancelResume();session.finish(true);app.processEvents();assert(plays==1 && !forward->isChecked());
    forward->setChecked(true);session.begin();session.finish(false);assert(plays==1 && !forward->isChecked());
    // The native Play handler may keep processing events until playback is
    // stopped. A second jog must work from inside that nested event loop.
    int nestedJogs=0;bool entered=false;
    QObject::connect(forward,&QPushButton::clicked,&player,[&]{
        if(entered)return;entered=true;
        QEventLoop playbackLoop;
        QTimer::singleShot(0,&playbackLoop,[&]{
            session.begin();assert(!forward->isChecked());++nestedJogs;
            session.finish(true);
            QTimer::singleShot(0,&playbackLoop,&QEventLoop::quit);
        });
        playbackLoop.exec();
    });
    forward->setChecked(true);session.begin();session.finish(true);
    assert(!forward->isChecked());app.processEvents();
    assert(nestedJogs==1 && forward->isChecked());
    // Two contact sequences may meet before the queued resume is dispatched.
    const int priorStops=stops,priorPlays=plays;
    session.begin();session.finish(true);session.begin();app.processEvents();
    assert(stops==priorStops+1 && plays==priorPlays && !forward->isChecked());
    session.finish(true);app.processEvents();assert(plays==priorPlays+1 && forward->isChecked());
    std::puts("Playback session preserves direction across repeated and reentrant gestures and respects explicit cancellation");
}
