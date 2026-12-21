// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/trackpadplaybacksession.h"
#include <QPushButton>
#include <QVBoxLayout>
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
    session.begin();session.finish(true);assert(stops==0 && plays==0 && reversePlays==0);
    forward->setChecked(true);session.begin();assert(stops==1 && !forward->isChecked());session.finish(true);assert(plays==1 && forward->isChecked());
    forward->setChecked(false);reverse->setChecked(true);session.begin();assert(stops==2 && !reverse->isChecked());session.finish(true);assert(reversePlays==1 && reverse->isChecked());
    session.begin();assert(stops==3);stop->click();session.finish(true);assert(reversePlays==1 && !reverse->isChecked());
    forward->setChecked(true);session.begin();session.cancelResume();session.finish(true);assert(plays==1 && !forward->isChecked());
    forward->setChecked(true);session.begin();session.finish(false);assert(plays==1 && !forward->isChecked());
    std::puts("Playback session preserves pause or native direction and respects explicit cancellation");
}
