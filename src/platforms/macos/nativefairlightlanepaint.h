// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolorpaint.h"
#include "nativeactivetimeline.h"
#include "nativedocumenttrackidentity.h"
#include "nativefairlightclipfill.h"
#include "nativefairlightdrawing.h"
#include "nativefairlightpixmap.h"
#include "nativefairlighttrackselection.h"
#include "nativepointerlease.h"
#include "nativetimelinelanerecord.h"
#include "../../core/diagnostics.h"
#include "../../core/lanecolormetadata.h"
#include <QDynamicPropertyChangeEvent>
#include <QStyle>
#include <QTimer>
#include <utility>

namespace Unbound {
// Prepare lane textures from the shared document record and submit them during
// Fairlight's native timeline background draw, before the clip and grid passes.
class MacNativeFairlightLanePaint : public QObject {
  public:
    MacNativeFairlightLanePaint(QObject *parent, std::function<bool()> enabled)
        : QObject(parent), enabled(std::move(enabled)) {
        qApp->installEventFilter(this);
        refresh();
    }

    ~MacNativeFairlightLanePaint() override {
        if (state().owner == this) state().owner = nullptr;
        if (!clipScope.release()) logEvent("clip-color.fairlight.native-draw.release-failed");
        if (lease.hasLease() && !lease.release().ok())
            logEvent("lane-color.fairlight.native-draw.release-failed");
    }

    void refresh(bool invalidate = false) {
        invalidateOnRefresh |= invalidate;
        if (pending) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            prepare();
        });
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        switch (event->type()) {
        case QEvent::DynamicPropertyChange:
            if (object == page &&
                static_cast<QDynamicPropertyChangeEvent *>(event)->propertyName() == "openGateFairlightClipPaintRevision")
                refresh(true);
            break;
        case QEvent::Show:
        case QEvent::Hide:
        case QEvent::Resize:
        case QEvent::MouseButtonRelease:
        case QEvent::Wheel:
        case QEvent::KeyRelease: {
            const auto widget = qobject_cast<QWidget *>(object);
            if (!widget) break;
            if (widget->objectName() == "WStackPage_Audio" ||
                widget->objectName() == "FL TrackControls" ||
                widget->objectName() == "timelineGLFrame" || (page && page->isAncestorOf(widget)))
                refresh();
            break;
        }
        default: break;
        }
        return false;
    }

  private:
    using Rect = MacNativeFairlightPixmap::Rect;
    using Color = MacNativeFairlightPixmap::Color;
    struct Tile {
        QJsonObject appearance;
        QRect bounds;
        MacNativeFairlightPixmap::Pixmap pixmap;
    };
    struct Binding {
        MacNativeFairlightPixmap::Api api;
        MacNativeFairlightLanePaint *owner = nullptr;
        std::uintptr_t slide = 0;
    };
    static Binding &state() {
        static auto *value = new Binding;
        return *value;
    }

    std::function<bool()> enabled;
    QPointer<QWidget> page, canvas;
    QPointer<QObject> sequence;
    QHash<QString, Tile> tiles;
    NativePointerLease lease;
    MacNativeFairlightDrawing::ClipScope clipScope;
    LaneColorPaint raster;
    MacNativeFairlightClipFill clipFill;
    QSize canvasSize;
    int scrollbarExtent = 0;
    bool pending = false, logged = false, loggedClip = false;
    unsigned clipSamples = 0;
    bool invalidateOnRefresh = false;

    static void draw(void *renderer, const Rect *rects, int count, const void *pen,
                     const Color &fill, int radius, int corners) {
        auto &binding = state();
        binding.api.fill(renderer, rects, count, pen, fill, radius, corners);
        if (count != 1 || !rects || !qApp || QThread::currentThread() != qApp->thread()) return;
        const auto caller = std::uintptr_t(__builtin_return_address(0));
        if (auto owner = binding.owner) {
            if (caller == binding.slide + 0xc8c9ac && radius == 0)
                owner->paint(renderer, *rects, fill);
            else if (caller == binding.slide + 0xc8f7b8)
                owner->paintClip(renderer, *rects, radius, std::uintptr_t(__builtin_frame_address(0)));
        }
    }

    bool attach() {
        if (lease.hasLease()) return true;
        const auto fairlight = MacNativeImageVerification::supportedFairlightImage();
        const auto api = MacNativeFairlightPixmap::api();
        if (!fairlight.valid || !api.available()) return false;
        Dl_info module{};
        if (!dladdr(reinterpret_cast<const void *>(draw), &module) ||
            !dlopen(module.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE)) return false;
        auto &binding = state();
        binding.api = api;
        binding.slide = fairlight.slide;
        binding.owner = this;
        if (!lease.acquire(fairlight.slide + 0x1c9e358,
            std::uintptr_t(api.fill), std::uintptr_t(draw)).ok()) return false;
        logEvent("clip-color.fairlight.native-draw.binding", {{"attached", clipScope.attach(fairlight.slide)}});
        return true;
    }

    QWidget *audioPage() const {
        for (auto window : QApplication::topLevelWidgets())
            if (window->objectName() == "UiMainWindow")
                if (auto audio = window->findChild<QWidget *>("WStackPage_Audio"); audio && audio->isVisible())
                    return audio;
        return nullptr;
    }

    void prepare() {
        const bool invalidate = std::exchange(invalidateOnRefresh, false);
        page = enabled() ? audioPage() : nullptr;
        canvas = page ? page->findChild<QWidget *>("timelineGLFrame") : nullptr;
        const auto controls = page ? page->findChild<QWidget *>("FL TrackControls") : nullptr;
        const auto active = MacNativeActiveTimeline::sequence();
        clipFill.invalidate();
        const bool hadTiles = !tiles.isEmpty();
        if (!canvas || !controls || sequence != active) tiles.clear();
        sequence = active;
        if (!canvas || !controls || !sequence) return;
        attach();

        QString status;
        const auto current = [this, active] { return canvas && canvas->isVisible() && sequence == active &&
            MacNativeActiveTimeline::sequence() == active; };
        const auto record = MacNativeTimelineLaneRecord::inspect(active, status, current);
        const auto paints = record && record->manifest
            ? LaneColorMetadata([record] { return record->manifest; }, {}).snapshot() : std::nullopt;
        if (!paints || paints->isEmpty()) {
            tiles.clear();
            if (invalidate || hadTiles) invalidateTimeline();
            return;
        }

        const auto rows = MacNativeFairlightTrackSelection::read(controls);
        const auto api = MacNativeFairlightPixmap::api();
        if (!rows || !api.available()) {
            tiles.clear();
            if (invalidate || hadTiles) invalidateTimeline();
            return;
        }
        canvasSize = canvas->size();
        scrollbarExtent = canvas->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, canvas);
        const auto trackTop = canvas->mapFromGlobal(controls->mapToGlobal(QPoint())).y();
        QHash<QString, Tile> next;
        bool changed = false;
        for (const auto &row : *rows) {
            if (row.audioIndex < 0 || row.bounds.isEmpty()) continue;
            const auto model = MacNativeActiveTimeline::audioTrack(sequence, row.audioIndex);
            const auto key = MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(model.data())).key();
            const auto paint = paints->constFind(key);
            if (paint == paints->cend() || paint->opacity <= 0) continue;
            const QRect bounds(0, trackTop + row.bounds.y(), canvasSize.width(), row.bounds.height());
            const auto visible = bounds.intersected(QRect(0, trackTop, canvasSize.width(), canvasSize.height() - trackTop));
            if (visible.isEmpty() || qint64(visible.width()) * visible.height() > 2 * 1024 * 1024) continue;
            const auto appearance = paint->json();
            const auto cached = tiles.constFind(key);
            if (cached != tiles.cend() && cached->appearance == appearance && cached->bounds == visible) {
                next.insert(key, *cached);
                continue;
            }
            QImage image(visible.size(), QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) continue;
            image.fill(Qt::transparent);
            {
                QPainter painter(&image);
                painter.translate(-visible.topLeft());
                raster.draw(painter, bounds, visible, *paint);
            }
            auto pixmap = api.create(image, 0);
            if (pixmap.resource) {
                next.insert(key, {appearance, visible, std::move(pixmap)});
                changed = true;
            }
        }
        changed |= next.size() != tiles.size();
        tiles = std::move(next);
        if (!tiles.isEmpty()) attach();
        if (invalidate || changed) invalidateTimeline();
    }

    void paintClip(void *renderer, const Rect &rect, int radius, std::uintptr_t frame) {
        const auto current = [this] { return canvas && canvas->isVisible() && sequence; };
        const auto clip = MacNativeFairlightDrawing::ClipScope::clip();
        if (const auto failure = clipFill.paint(renderer, rect, radius, clip, current)) {
            if (clipSamples++ < 6) {
                QJsonArray callers;
                for (int depth = 0; depth < 16 && frame && frame % 16 == 0; ++depth) {
                    std::uintptr_t record[2]{};
                    if (!MacNativeImageVerification::copyMemory(frame, record, sizeof(record))) break;
                    const auto offset = record[1] - state().slide;
                    callers.append(offset <= 0x105d208 ? QString::number(offset, 16) : QString{});
                    if (record[0] <= frame || record[0] - frame > 65536) break;
                    frame = record[0];
                }
                logEvent("clip-color.fairlight.fill.unresolved", {{"reason", failure}, {"callers", callers}});
            }
            return;
        }
        if (!loggedClip) {
            loggedClip = true;
            logEvent("clip-color.fairlight.native-draw");
        }
    }

    void invalidateTimeline() {
        if (!page || !canvas) return;
        if (!MacNativeFairlightDrawing::invalidate(page)) {
            canvas->update();
            logEvent("lane-color.fairlight.invalidate.unavailable");
        }
    }

    void paint(void *renderer, const Rect &base, const Color &color) {
        const auto exactGrey = [](float component, int expected) {
            return qAbs(component * 255.f - expected) < .1f;
        };
        if (tiles.isEmpty() || !canvas || !canvas->isVisible() || base.left != 0 || base.top != 0 ||
            base.right > canvasSize.width() || base.bottom > canvasSize.height() ||
            canvasSize.width() - base.right > scrollbarExtent + 2 ||
            canvasSize.height() - base.bottom > scrollbarExtent + 2 ||
            !exactGrey(color.red, 40) || !exactGrey(color.green, 40) ||
            !exactGrey(color.blue, 46) || color.alpha != 1) return;
        if (!logged) {
            logged = true;
            logEvent("lane-color.fairlight.native-draw", {{"tracks", tiles.size()}});
        }
        const auto &api = state().api;
        for (const auto &tile : tiles) {
            const auto &bounds = tile.bounds;
            const float bottom = qMin(float(bounds.y() + bounds.height()), base.bottom);
            if (bottom <= bounds.y()) continue;
            const Rect destination{0, float(bounds.y()), base.right, bottom};
            const Rect source{0, 0, base.right, bottom - bounds.y()};
            api.draw(renderer, destination, tile.pixmap, source, false);
        }
    }
};
} // namespace Unbound
