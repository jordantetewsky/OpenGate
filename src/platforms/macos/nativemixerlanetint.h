// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/diagnostics.h"
#include "../../core/lanecolormetadata.h"
#include "../../core/lanecolorpaint.h"
#include "nativeactivetimeline.h"
#include "nativefairlightcolorfill.h"
#include "nativefairlightcolorimage.h"
#include "nativefairlightbusidentity.h"
#include "nativefairlightpixmap.h"
#include "nativedocumenttrackidentity.h"
#include "nativepointerlease.h"
#include "nativetimelinelanerecord.h"
#include "nativelanehandoff.h"
#include <QAbstractScrollArea>
#include <QEvent>
#include <QRegion>
#include <QScopeGuard>
#include <QTimer>
#include <QWidget>
#include <dlfcn.h>

namespace Unbound {
// Both mixers draw their strips through UiMixerTrackItem. Cache the current
// document swatches outside the native paint and replace only background fills.
class MacNativeMixerLaneTint : public QObject {
  public:
    MacNativeMixerLaneTint(QObject *parent, std::function<bool()> enabled)
        : QObject(parent), enabled(std::move(enabled)) {
        qApp->installEventFilter(this);
        refresh();
    }

    ~MacNativeMixerLaneTint() override {
        owner = nullptr;
        const auto paintReleased = paintLease.release().ok();
        const auto fillReleased = fillLease.detach();
        if (!paintReleased || !fillReleased)
            logEvent("lane-color.mixer.release-failed");
    }

    void refresh() {
        if (pending) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            reload();
        });
    }

    void present(const LaneColorMetadata::Assignments &assignments) {
        const auto sequence = enabled() ? MacNativeActiveTimeline::sequence() : QPointer<QObject>{};
        project(sequence, assignments);
    }

  protected:
    bool eventFilter(QObject *target, QEvent *event) override {
        if (event->type() == QEvent::Show &&
            (isMixerView(target) || target->inherits("UiFLAudioMixer") || target->objectName() == "WStackPage_Audio" ||
             target->objectName() == "WStackPage_Conform")) refresh();
        return false;
    }

  private:
    using Paint = void (*)(void *, void *, const QRegion &);
    using Pixmap = MacNativeFairlightPixmap::Pixmap;
    using DrawPixmap = void (*)(void *, const QRectF &, const Pixmap &, const QRectF &, bool);
    static inline DrawPixmap drawPixmap = nullptr;
    struct ChannelPaint {
        LaneColor tint;
        QRectF strip;
        QSize rasterSize;
        Pixmap gradient;
    };
    static inline Paint originalPaint = nullptr;
    static inline MacNativeMixerLaneTint *owner = nullptr;
    static inline thread_local ChannelPaint *channelPaint = nullptr;
    static inline thread_local const void *activePainter = nullptr;

    std::function<bool()> enabled;
    static constexpr qint32 audioChannelKind = -2;
    using Channel = MacNativeFairlightBusIdentity::Channel;
    QHash<Channel, ChannelPaint> channels;
    NativePointerLease paintLease;
    MacNativeFairlightColorFill fillLease;
    std::optional<MacNativeFairlightColorImage::Binding> native;
    bool pending = false, redrawPending = false, logged = false;

    static void paint(void *part, void *painter, const QRegion &exposed) {
        if (!qApp || QThread::currentThread() != qApp->thread() || !owner || owner->channels.isEmpty())
            return originalPaint(part, painter, exposed);
        const auto previousPaint = channelPaint;
        const auto previousPainter = activePainter;
        const auto restore = qScopeGuard([&] { channelPaint = previousPaint; activePainter = previousPainter; });
        channelPaint = nullptr;
        activePainter = painter;
        const auto address = std::uintptr_t(part);
        std::uintptr_t table = 0;
        qint32 channel[2]{};
        using MacNativeImageVerification::copyMemory;
        if (address >= 16 && copyMemory(address, &table, sizeof(table)) &&
            table == owner->native->slide + owner->native->trackVtable &&
            copyMemory(address - 16 + 0x258, channel, sizeof(channel))) {
            const auto kind = MacNativeFairlightBusIdentity::canonicalKind(channel[0], owner->native->flexDspKind);
            const auto assignment = owner->channels.find({kind, channel[1]});
            if (assignment != owner->channels.end()) {
                int edges[4]{};
                // The verified geometry getter returns the four inclusive QRect edges.
                if (copyMemory(address + 0x40, edges, sizeof(edges))) {
                    const auto width = qint64(edges[2]) - edges[0] + 1;
                    const auto height = qint64(edges[3]) - edges[1] + 1;
                    if (width > 2 && width <= 1024 && height > 2 && height <= 8192) {
                        channelPaint = &assignment.value();
                        channelPaint->strip = QRectF(0, 0, width - 1, height - 1);
                        fillTint(painter, channelPaint->strip, QColor(37, 37, 43));
                    }
                }
            }
        }
        originalPaint(part, painter, exposed);
    }

    static void fillTint(void *painter, const QRectF &bounds, const QColor &background) {
        auto &paint = *channelPaint;
        const auto &style = paint.tint.swatch;
        if (style.stops.isEmpty()) {
            const auto alpha = paint.tint.opacity / 100.0;
            const auto mix = [alpha](double a, double b) { return a + (b - a) * alpha; };
            MacNativeFairlightColorFill::stock(painter, bounds, QColor::fromRgbF(
                mix(background.redF(), style.color.redF()),
                mix(background.greenF(), style.color.greenF()),
                mix(background.blueF(), style.color.blueF())));
            return;
        }

        MacNativeFairlightColorFill::stock(painter, bounds, background);
        // The native QBrush overload rejects gradient brushes. Upload a small
        // raster once and use the native pixmap path for each background region.
        const auto size = paint.strip.size().toSize().boundedTo(QSize(128, 256));
        if (paint.rasterSize != size || !paint.gradient.resource) {
            const auto api = MacNativeFairlightPixmap::api();
            if (!api.available()) return;
            QImage image(size, QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) return;
            image.fill(Qt::transparent);
            const QRectF target(QPointF(0, 0), QSizeF(size));
            {
                QPainter raster(&image);
                LaneColorPaint().draw(raster, target, target, paint.tint);
            }
            paint.gradient = api.create(image, 0);
            paint.rasterSize = size;
        }
        const auto region = bounds.intersected(paint.strip);
        if (!paint.gradient.resource || region.isEmpty()) return;
        const auto scale = QTransform::fromScale(size.width() / paint.strip.width(),
                                                 size.height() / paint.strip.height());
        drawPixmap(painter, region, paint.gradient, scale.mapRect(region), false);
    }

    static bool fill(MacNativeFairlightColorFill::Fill, std::uintptr_t call,
                     void *painter, const QRectF &bounds, const QColor &background) {
        if (!channelPaint || painter != activePainter || !owner) return false;
        if (!owner->native->isBackgroundCall(call) ||
            bounds.width() < 35 || bounds.height() < 12 || background.alpha() != 255) return false;
        fillTint(painter, bounds, background);
        if (!owner->logged) {
            owner->logged = true;
            logEvent("lane-color.mixer.native-draw");
        }
        return true;
    }

    bool attach() {
        if (paintLease.hasLease()) return true;
        const auto binding = MacNativeFairlightColorImage::resolve();
        if (!binding) return false;
        drawPixmap = reinterpret_cast<DrawPixmap>(dlsym(RTLD_DEFAULT,
            "_ZN8BmdDavUI17UiGraphicsPainter10drawPixmapERK6QRectFRKNS_8UiPixmapES3_b"));
        Dl_info module{};
        if (!drawPixmap || !dladdr(reinterpret_cast<const void *>(fill), &module) ||
            !dlopen(module.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE)) return false;
        originalPaint = reinterpret_cast<Paint>(binding->slide + binding->paint);
        if (!fillLease.attach(fill, binding->slide)) return false;
        if (!paintLease.acquire(binding->slide + binding->paintSlot,
                                std::uintptr_t(originalPaint), std::uintptr_t(paint)).ok()) {
            if (!fillLease.detach()) logEvent("lane-color.mixer.release-failed");
            return false;
        }
        native = binding;
        owner = this;
        return true;
    }

    void reload() {
        const auto sequence = enabled() ? MacNativeActiveTimeline::sequence() : QPointer<QObject>{};
        if (!sequence) return project({}, {});
        QString status;
        const auto current = [sequence] { return MacNativeActiveTimeline::sequence() == sequence; };
        const auto record = MacNativeTimelineLaneRecord::inspect(sequence, status, current);
        const auto assignments = record && record->manifest
            ? LaneColorMetadata([record, sequence, current] {
                    return MacNativeLaneHandoff::read(sequence, *record, current);
                }, {}).snapshot() : std::nullopt;
        project(sequence, assignments.value_or(LaneColorMetadata::Assignments{}));
    }

    static bool isMixerView(const QObject *widget) {
        return widget->inherits("UiMixerGraphicsView") || widget->objectName() == "FL Mixer";
    }

    void redraw() {
        for (auto *view : QApplication::allWidgets()) {
            if (!view->isVisible() || !isMixerView(view)) continue;
            auto *scrollArea = qobject_cast<QAbstractScrollArea *>(view);
            auto *surface = scrollArea ? scrollArea->viewport() : view;
            surface->update();
            surface->repaint();
        }
    }

    void project(const QPointer<QObject> &sequence, const LaneColorMetadata::Assignments &assignments) {
        QHash<Channel, ChannelPaint> next;
        if (sequence && !assignments.isEmpty()) {
            for (int index = 0; index < 512; ++index) {
                const auto track = MacNativeActiveTimeline::audioTrack(sequence, index);
                if (!track) break;
                const auto key = MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(track.data())).key();
                const auto assignment = assignments.constFind(key);
                if (assignment == assignments.cend()) continue;
                next.insert({audioChannelKind, index},
                    {laneSurfaceTint(assignment.value(), LaneTintSurface::MixerStrip), {}, {}, {}});
            }
            for (auto entry = assignments.cbegin(); entry != assignments.cend(); ++entry)
                if (const auto bus = MacNativeFairlightBusIdentity::fromKey(entry.key()))
                    next.insert(*bus,
                        {laneSurfaceTint(entry.value(), LaneTintSurface::MixerStrip), {}, {}, {}});
        }
        const bool same = next.size() == channels.size() &&
            [this, &next] {
                for (auto entry = next.cbegin(); entry != next.cend(); ++entry) {
                    const auto old = channels.constFind(entry.key());
                    if (old == channels.cend() || old->tint.opacity != entry->tint.opacity ||
                        !(old->tint.swatch == entry->tint.swatch)) return false;
                }
                return true;
            }();
        if (same && (next.isEmpty() || paintLease.hasLease())) return;
        channels = std::move(next);
        if (!channels.isEmpty() && !attach()) return;
        redraw();
        // A popup can still own the native update while its action is being
        // triggered. Submit the redraw again after the action unwinds.
        if (redrawPending) return;
        redrawPending = true;
        QTimer::singleShot(0, this, [this] {
            redrawPending = false;
            redraw();
        });
    }
};
} // namespace Unbound
