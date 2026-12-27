// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QEvent>
#include <QSplitter>
#include <QLayout>
#include "dockedmixerfit.h"

namespace Unbound {
// The fixed bus provides the current strip width, including Resolve's UI scale.
// Keep the native divider and any frame margins in the managed minimum.
class MixerWidthAllowance : public QObject {
public:
    ~MixerWidthAllowance() { restore(); }
    void apply(QWidget *surface) {
        restore();
        if (!surface || surface->objectName() != "frameEditAudioMeter") return;
        auto *frame = surface->findChild<QWidget *>("frameEditAudioMixer");
        if (!frame) return;
        auto *splitter = frame->findChild<QSplitter *>("splitterMixers");
        if (!splitter || splitter->count() != 2) return;
        auto *tracks = splitter->widget(0);
        auto *bus = splitter->widget(1);
        if (tracks->objectName() != "mixerTracksView" || bus->objectName() != "mixerNonTracksView") return;
        const int strip = bus->minimumWidth();
        if (strip <= 0 || tracks->minimumWidth()<strip ||
            (strip!=bus->maximumWidth() && bus->width()!=strip)) return;
        const int nativeFloor=tracks->minimumWidth()+strip+splitter->handleWidth();
        if(tracks->minimumWidth()>strip)resizeMinimum(tracks,strip);
        for (auto *widget : {frame, surface}) {
            const int minimum = strip+qMax(0,widget->minimumWidth()-nativeFloor);
            if (minimum < widget->minimumWidth()) resizeMinimum(widget, minimum);
        }
        split=splitter;
        stripWidth=strip;
        split->installEventFilter(this);
        updateBus();
    }
    int minimumWidth() const {
        if(!split)return 240;
        return stripWidth+split->contentsMargins().left()+split->contentsMargins().right();
    }
    void fitDock(QWidget *panel) {dock.attach(panel,split,stripWidth);}
    void releaseDock() {dock.detach();}
    void restore() {
        dock.detach();
        if(split)split->removeEventFilter(this);
        if(hiddenBus)hiddenBus->show();
        hiddenBus=nullptr;
        split=nullptr;
        for (const auto &entry : saved)
            if (entry.widget) entry.widget->setMinimumWidth(entry.width);
        saved.clear();
    }
    void abandonForQuit() {
        dock.detach();
        if(split)split->removeEventFilter(this);
        hiddenBus=nullptr;
        split=nullptr;
        saved.clear();
    }
private:
    DockedMixerFit dock;
    QPointer<QSplitter> split;
    QPointer<QWidget> hiddenBus;
    int stripWidth=0;
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==split && (event->type()==QEvent::Resize || event->type()==QEvent::Show ||
                             event->type()==QEvent::LayoutRequest))updateBus();
        return false;
    }
    void updateBus() {
        if(!split || split->count()!=2 || split->widget(0)->isHidden())return;
        auto *tracks=split->widget(0);
        if(tracks->minimumWidth()>stripWidth)tracks->setMinimumWidth(stripWidth);
        auto *bus=split->widget(1);
        if(split->contentsRect().width()<2*stripWidth+split->handleWidth()) {
            if(!bus->isHidden()) {
                hiddenBus=bus;
                bus->hide();
            }
        } else if(hiddenBus==bus) {
            hiddenBus=nullptr;
            bus->show();
        }
    }
    struct Minimum {
        QPointer<QWidget> widget;
        int width;
    };
    QVector<Minimum> saved;
    void resizeMinimum(QWidget *widget, int width) {
        saved.append({widget, widget->minimumWidth()});
        widget->setMinimumWidth(width);
    }
};
}
