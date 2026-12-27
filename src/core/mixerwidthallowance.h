// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QSplitter>

namespace Unbound {
// The fixed bus provides the current strip width, including Resolve's UI scale.
// Keep the native divider and any frame margins in the managed minimum.
class MixerWidthAllowance {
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
        const int reduction = tracks->minimumWidth() - strip;
        if (strip <= 0 || strip != bus->maximumWidth() || reduction <= 0) return;
        const int floor = 2 * strip + splitter->handleWidth();
        resizeMinimum(tracks, strip);
        for (auto *widget : {frame, surface}) {
            const int minimum = qMax(floor, widget->minimumWidth() - reduction);
            if (minimum < widget->minimumWidth()) resizeMinimum(widget, minimum);
        }
    }
    void restore() {
        for (const auto &entry : saved)
            if (entry.widget) entry.widget->setMinimumWidth(entry.width);
        saved.clear();
    }
    void abandonForQuit() { saved.clear(); }
private:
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
