// SPDX-License-Identifier: MIT
#include "../../../src/core/mixerwidthallowance.h"
#include "../../../src/core/panelwidth.h"
#include <QApplication>
#include <QVBoxLayout>
#include <cassert>

int main(int argc, char **argv) {
    QApplication app(argc, argv);

    Unbound::MixerWidthAllowance width;
    auto mixer=new QWidget;
    mixer->setObjectName("frameEditAudioMeter");
    mixer->setMinimumWidth(201);
    auto nativeLayout=new QVBoxLayout(mixer);
    nativeLayout->setContentsMargins(0,0,0,0);
    auto frame=new QWidget(mixer);
    frame->setObjectName("frameEditAudioMixer");
    frame->setMinimumWidth(201);
    auto splitter=new QSplitter(frame);
    splitter->setObjectName("splitterMixers");
    splitter->setHandleWidth(1);
    auto tracks=new QWidget(splitter);
    tracks->setObjectName("mixerTracksView");
    tracks->setMinimumWidth(133);
    auto bus=new QWidget(splitter);
    bus->setObjectName("mixerNonTracksView");
    bus->setFixedWidth(67);
    auto row=new QVBoxLayout(frame);
    row->setContentsMargins(0,0,0,0);
    row->addWidget(splitter);
    nativeLayout->addWidget(frame);

    width.apply(mixer);
    QWidget dock;
    dock.setMinimumWidth(240);
    Unbound::PanelWidthAllowance group;
    group.apply(&dock,width.minimumWidth());
    assert(dock.minimumWidth()==67);
    group.restore();
    assert(dock.minimumWidth()==240);
    mixer->resize(135, 240);
    mixer->show();
    app.processEvents();
    assert(mixer->minimumWidth()==67 && frame->minimumWidth()==67 && tracks->minimumWidth()==67);
    assert(tracks->width()==67 && bus->width()==67 && bus->isVisible());
    QSplitter host;
    host.setHandleWidth(1);
    auto *timeline=new QWidget(&host);
    host.addWidget(timeline);
    host.addWidget(mixer);
    host.resize(641,240);
    host.show();
    host.setSizes({421,219});
    width.fitDock(mixer);
    app.processEvents();
    assert(mixer->width()==202 && timeline->width()==438);
    width.releaseDock();
    mixer->setParent(nullptr);
    mixer->show();
    mixer->resize(67,240);
    app.processEvents();
    assert(mixer->width()==67 && tracks->width()==67 && tracks->isVisible() && bus->isHidden());
    tracks->setMinimumWidth(133);
    QEvent request(QEvent::LayoutRequest);
    app.sendEvent(splitter,&request);
    assert(tracks->minimumWidth()==67);
    mixer->resize(135,240);
    app.processEvents();
    assert(tracks->width()==67 && bus->width()==67 && bus->isVisible());
    mixer->resize(67,240);
    app.processEvents();
    width.restore();
    assert(bus->isVisible());
    assert(frame->minimumWidth()==201 && tracks->minimumWidth()==133 && mixer->minimumWidth()==201);
    delete mixer;
}
