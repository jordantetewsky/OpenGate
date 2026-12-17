// SPDX-License-Identifier: MIT
#pragma once
#include "fairlightlanecolors.h"
#include "fairlightpainterpass.h"
#include <QAbstractScrollArea>
#include <QRegion>
#include <QScopeGuard>

namespace Unbound {
// Map the saved track UUIDs to the Mixer channel IDs and decorate just the
// native strip background. The strip still draws all of its controls.
class WindowsFairlightMixerPaint {
  public:
    using PainterPass = WindowsFairlightGraphics::PainterPass;
    explicit WindowsFairlightMixerPaint(PainterPass &pass) : pass(pass) {
        pass.mixer = [this](auto caller, auto painter, const auto &rect, const auto &color) {
            if (!active || painter != activePainter || color.alpha() != 255 ||
                rect.width() < 35 || rect.height() < 12) return;
            switch (caller) {
            case 0x1fddee: case 0x1fde6e: case 0x1fdf83: case 0x1fdff3:
            case 0x1fe0e4: case 0x1fe1f4:
                decorate(painter, rect);
                break;
            }
        };
    }

    ~WindowsFairlightMixerPaint() { if (owner == this) owner = nullptr; }

    void present(quintptr image, const QPointer<QObject> &sequence,
                 const LaneColorMetadata::Assignments &assignments) {
        QHash<QPair<int, int>, Channel> nextAudio;
        QHash<QString, Channel> nextBuses;
        for (int index = 0; sequence && !assignments.isEmpty() && index < 512; ++index) {
            const auto track = WindowsFairlightLaneColors::audioTrack(sequence, index);
            if (!track.model) break;
            const auto assignment = assignments.constFind(track.key());
            if (assignment == assignments.cend()) continue;
            const auto key = qMakePair(-2, index);
            nextAudio.insert(key, channel(audio.value(key), *assignment));
        }
        if (sequence) for (auto it = assignments.cbegin(); it != assignments.cend(); ++it)
            if (it.key().startsWith("fairlight-bus-") || it.key().startsWith("fairlight-flexbus-"))
                nextBuses.insert(it.key(), channel(buses.value(it.key()), it.value()));
        if (same(audio, nextAudio) && same(buses, nextBuses) &&
            ((nextAudio.isEmpty() && nextBuses.isEmpty()) || owner == this)) return;
        audio = std::move(nextAudio);
        buses = std::move(nextBuses);
        if ((!audio.isEmpty() || !buses.isEmpty()) && !attach(image)) return;
        for (auto view : QApplication::allWidgets()) {
            if (!view->isVisible() || (!view->inherits("UiMixerGraphicsView") && view->objectName() != "FL Mixer"))
                continue;
            const auto scroll = qobject_cast<QAbstractScrollArea *>(view);
            (scroll ? scroll->viewport() : view)->update();
        }
    }

  private:
    struct Channel {
        LaneColor tint;
        QJsonObject appearance;
        QSize rasterSize;
        std::shared_ptr<WindowsFairlightGraphics::Pixmap> pixmap;
    };
    using Paint = void (*)(void *, void *, const QRegion &);
    using GetRect = void *(*)(const void *, QRect *);
    static inline Paint stock = nullptr;
    static inline WindowsFairlightMixerPaint *owner = nullptr;
    PainterPass &pass;
    WindowsFairlightGraphics::Slot paintSlot;
    QHash<QPair<int, int>, Channel> audio;
    QHash<QString, Channel> buses;
    quintptr base = 0;
    GetRect geometry = nullptr;
    Channel *active = nullptr;
    void *activePainter = nullptr;
    QRectF strip;

    static Channel channel(Channel previous, const LaneColor &assignment) {
        auto tint = laneSurfaceTint(assignment, LaneTintSurface::MixerStrip);
        const auto json = tint.json();
        if (previous.appearance == json) return previous;
        return {std::move(tint), json, {}, {}};
    }

    template<class Key> static bool same(const QHash<Key, Channel> &before, const QHash<Key, Channel> &after) {
        if (before.size() != after.size()) return false;
        for (auto entry = after.cbegin(); entry != after.cend(); ++entry) {
            const auto previous = before.constFind(entry.key());
            if (previous == before.cend() || previous->appearance != entry->appearance) return false;
        }
        return true;
    }

    bool attach(quintptr image) {
        if (owner == this) return true;
        if (owner || !pass.attach(image)) return false;
        geometry = reinterpret_cast<GetRect>(GetProcAddress(WindowsFairlightGraphics::verifiedImage(),
            "?GetRect@UiGraphicsViewItemBase@BmdDavUI@@QEBA?AVQRect@@XZ"));
        if (!stock) stock = reinterpret_cast<Paint>(image + 0x1fdd00);
        if (!geometry || !paintSlot.attach(image + 0x12b7c40, quintptr(stock), quintptr(paint))) return false;
        base = image;
        owner = this;
        return true;
    }

    Channel *trackChannel(int kind, int id) {
        if (kind == -2) {
            const auto it = audio.find({kind, id});
            return it == audio.end() ? nullptr : &it.value();
        }
        const auto it = buses.find(WindowsNativeFairlightRows::busKey(kind, id));
        return it == buses.end() ? nullptr : &it.value();
    }

    static void paint(void *part, void *painter, const QRegion &exposed) {
        if (!qApp || QThread::currentThread() != qApp->thread() || !owner ||
            (owner->audio.isEmpty() && owner->buses.isEmpty())) return stock(part, painter, exposed);
        auto &self = *owner;
        const auto previous = self.active;
        const auto previousPainter = self.activePainter;
        const auto previousStrip = self.strip;
        const auto restore = qScopeGuard([&] {
            self.active = previous;
            self.activePainter = previousPainter;
            self.strip = previousStrip;
        });
        self.active = nullptr;
        self.activePainter = painter;
        quintptr table = 0;
        int channelId[2]{};
        using WindowsNativeEditTrackIdentity::read;
        if (read(quintptr(part), 0, table) && table == self.base + 0x12b7bf0 &&
            read(quintptr(part), 0x248, channelId)) {
            if (auto channel = self.trackChannel(channelId[0], channelId[1])) {
                QRect bounds;
                self.geometry(part, &bounds);
                if (bounds.width() > 2 && bounds.width() <= 1024 && bounds.height() > 2 && bounds.height() <= 8192) {
                    self.active = channel;
                    self.strip = QRectF(0, 0, bounds.width() - 1, bounds.height() - 1);
                    self.decorate(painter, self.strip);
                }
            }
        }
        stock(part, painter, exposed);
    }

    void decorate(void *painter, const QRectF &rect) {
        const auto area = strip.intersected(rect);
        if (area.isEmpty()) return;
        const auto size = strip.size().toSize().boundedTo(QSize(128, 256));
        if (active->rasterSize != size || !active->pixmap) {
            active->pixmap = pass.raster(size, active->tint);
            active->rasterSize = size;
        }
        if (!active->pixmap) return;
        const auto transform = QTransform::fromScale(size.width() / strip.width(), size.height() / strip.height());
        pass.composite(painter, area, *active->pixmap, transform.mapRect(area));
    }
};
} // namespace Unbound
