// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolorpaint.h"
#include "nativeactivetimeline.h"
#include "nativedocumenttrackidentity.h"
#include "nativefairlightclipfill.h"
#include "nativefairlightdrawing.h"
#include "nativefairlightheadertint.h"
#include "nativefairlightpixmap.h"
#include "nativefairlighttrackselection.h"
#include "nativepointerlease.h"
#include "nativetimelinelanerecord.h"
#include "nativelanehandoff.h"
#include "../../core/diagnostics.h"
#include "../../core/lanecolormetadata.h"
#include <QDynamicPropertyChangeEvent>
#include <QElapsedTimer>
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

    void present(const LaneColorMetadata::Assignments &assignments) {
        changeToDraw.start();
        projection = assignments;
        projectedSequence = MacNativeActiveTimeline::sequence();
        // Match the Edit paint sink: publish in the initiating event.
        prepare();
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
        MacNativeFairlightLaneBinding::Binding renderer{};
    };
    static Binding &state() {
        static auto *value = new Binding;
        return *value;
    }

    std::function<bool()> enabled;
    QPointer<QWidget> page, canvas;
    QPointer<QObject> sequence;
    QPointer<QObject> projectedSequence;
    std::optional<LaneColorMetadata::Assignments> projection;
    QHash<QString, Tile> tiles;
    NativePointerLease lease;
    MacNativeFairlightDrawing::ClipScope clipScope;
    LaneColorPaint raster;
    MacNativeFairlightClipFill clipFill;
    MacNativeFairlightHeaderTint headerTint;
    QSize canvasSize;
    int scrollbarExtent = 0;
    bool pending = false, logged = false, loggedClip = false;
    unsigned clipSamples = 0;
    bool invalidateOnRefresh = false, redrawPending = false;
    QElapsedTimer changeToDraw;

    static void draw(void *renderer, const Rect *rects, int count, const void *pen,
                     const Color &fill, int radius, int corners) {
        auto &binding = state();
        binding.api.fill(renderer, rects, count, pen, fill, radius, corners);
        if (count != 1 || !rects || !qApp) return;
        const auto caller = std::uintptr_t(__builtin_return_address(0));
        const bool guiThread = QThread::currentThread() == qApp->thread();
        MacNativeFairlightDrawing::traceFill(caller - binding.renderer.slide,
            rects->left, rects->top, rects->right, rects->bottom,
            fill.red, fill.green, fill.blue, fill.alpha, guiThread);
        if (!guiThread) return;
        if (auto owner = binding.owner) {
            if (caller == binding.renderer.slide + binding.renderer.laneFill && radius == 0)
                owner->paint(renderer, *rects, fill);
            else if (caller == binding.renderer.slide + binding.renderer.selectionFill && radius == 0)
                owner->paintSelection(renderer, *rects, fill);
            else if (binding.renderer.clipPaint && caller == binding.renderer.slide + 0xc8f7b8 &&
                     MacNativeFairlightDrawing::ClipScope::clip())
                owner->paintClip(renderer, *rects, radius, std::uintptr_t(__builtin_frame_address(0)));

        }
    }

    bool attach() {
        if (lease.hasLease()) return true;
        const auto fairlight = MacNativeFairlightLaneBinding::resolve();
        const auto api = MacNativeFairlightPixmap::api();
        if (!fairlight || !api.available()) return false;
        Dl_info module{};
        if (!dladdr(reinterpret_cast<const void *>(draw), &module) ||
            !dlopen(module.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE)) return false;
        auto &binding = state();
        binding.api = api;
        binding.renderer = *fairlight;
        binding.owner = this;
        const auto fillSlot = MacNativeFairlightColorImage::importSlot(std::uintptr_t(api.fill));
        if (!fillSlot || !lease.acquire(fillSlot,
            std::uintptr_t(api.fill), std::uintptr_t(draw)).ok()) return false;
        if (fairlight->clipPaint)
            logEvent("clip-color.fairlight.native-draw.binding",
                     {{"attached", clipScope.attach(fairlight->slide)}});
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
        canvas = MacNativeFairlightDrawing::timelineView(page);
        const auto controls = page ? page->findChild<QWidget *>("FL TrackControls") : nullptr;
        const auto active = MacNativeActiveTimeline::sequence();
        clipFill.invalidate();
        const bool hadTiles = !tiles.isEmpty();
        if (!canvas || !controls || sequence != active) tiles.clear();
        sequence = active;
        if (!canvas || !controls || !sequence) {
            headerTint.present(nullptr, {});
            return;
        }
        attach();
        canvasSize = canvas->size();

        QString status;
        const auto current = [this, active] { return canvas && canvas->isVisible() && sequence == active &&
            MacNativeActiveTimeline::sequence() == active; };
        auto paints = std::exchange(projection, std::nullopt);
        if (projectedSequence != active || !paints) {
            const auto record = MacNativeTimelineLaneRecord::inspect(active, status, current);
            paints = record && record->manifest
                ? LaneColorMetadata([record, active, current] {
                    return MacNativeLaneHandoff::read(active, *record, current);
                }, {}).snapshot() : std::nullopt;
        }
        if (!paints || paints->isEmpty()) {
            tiles.clear();
            headerTint.present(controls, {});
            if (invalidate || hadTiles) invalidateTimeline(hadTiles);
            return;
        }

        const auto rows = MacNativeFairlightTrackSelection::read(controls);
        const auto api = MacNativeFairlightPixmap::api();
        if (!rows || !api.available()) {
            tiles.clear();
            headerTint.present(controls, {});
            if (invalidate || hadTiles) invalidateTimeline(hadTiles);
            return;
        }
        scrollbarExtent = canvas->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, canvas);
        const auto trackTop = canvas->mapFromGlobal(controls->mapToGlobal(QPoint())).y();
        QHash<QString, Tile> next;
        QVector<MacNativeFairlightHeaderTint::Row> headers;
        bool changed = false;
        for (const auto &row : *rows) {
            if (row.bounds.isEmpty() || (!row.busChannel && row.audioIndex < 0)) continue;
            QString key;
            if (row.busChannel)
                key = MacNativeFairlightBusIdentity::key(*row.busChannel);
            else {
                const auto model = MacNativeActiveTimeline::audioTrack(sequence, row.audioIndex);
                key = MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(model.data())).key();
            }
            const auto paint = paints->constFind(key);
            if (paint == paints->cend()) continue;
            headers.append({row.bounds, *paint, row.busChannel &&
                row.busChannel->first == MacNativeFairlightBusIdentity::flexBusKind});
            if (paint->opacity <= 0) continue;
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
        headerTint.present(controls, headers);
        if (!tiles.isEmpty()) attach();
        if (invalidate || changed) invalidateTimeline(changed);
    }

    void paintClip(void *renderer, const Rect &rect, int radius, std::uintptr_t frame) {
        const auto current = [this] { return canvas && canvas->isVisible() && sequence; };
        const auto clip = MacNativeFairlightDrawing::ClipScope::clip();
        if (const auto failure = clipFill.paint(renderer, rect, radius, clip, canvasSize, current)) {
            if (clipSamples++ < 6) {
                QJsonArray callers;
                for (int depth = 0; depth < 16 && frame && frame % 16 == 0; ++depth) {
                    std::uintptr_t record[2]{};
                    if (!MacNativeImageVerification::copyMemory(frame, record, sizeof(record))) break;
                    const auto offset = record[1] - state().renderer.slide;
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

    void invalidateTimeline(bool laneChanged) {
        if (!page || !canvas) return;
        using MacNativeFairlightDrawing::Damage;
        const auto damage = laneChanged ? Damage::LaneBackground : Damage::ClipGraphics;
        if (!MacNativeFairlightDrawing::invalidate(canvas, damage))
            logEvent("lane-color.fairlight.invalidate.unavailable",
                     {{"background", laneChanged}});
        if (laneChanged && changeToDraw.isValid() && !redrawPending) {
            redrawPending = true;
            QTimer::singleShot(0, this, [this] {
                redrawPending = false;
                if (changeToDraw.isValid() && page && page->isVisible())
                    MacNativeFairlightDrawing::invalidate(canvas, Damage::LaneBackground);
            });
        }
        if (laneChanged && changeToDraw.isValid())
            logEvent("lane-color.fairlight.background-queued",
                {{"elapsed_ms", changeToDraw.nsecsElapsed() / 1000000.0}});
    }

    static bool rgb(const Color &color, int red, int green, int blue) {
        const auto matches = [](float component, int expected) {
            return qAbs(component * 255.f - expected) < .1f;
        };
        return color.alpha == 1 && matches(color.red, red) && matches(color.green, green) &&
            matches(color.blue, blue);
    }

    void paintSelection(void *renderer, const Rect &selection, const Color &color) {
        // The native highlight is still the base of the selected lane. Reapply
        // the lane material within that fill while the foreground is undrawn.
        if (!canvas || !canvas->isVisible() || !rgb(color, 67, 71, 77) ||
            selection.left != 0 || selection.right > canvasSize.width() ||
            canvasSize.width() - selection.right > scrollbarExtent + 2) return;
        const auto &api = state().api;
        for (const auto &tile : tiles) {
            const auto &bounds = tile.bounds;
            const float top = qMax(float(bounds.y()), selection.top);
            const float bottom = qMin(float(bounds.y() + bounds.height()), selection.bottom);
            if (bottom <= top) continue;
            const Rect destination{0, top, selection.right, bottom};
            const Rect source{0, top - bounds.y(), selection.right, bottom - bounds.y()};
            api.draw(renderer, destination, tile.pixmap, source, false);
        }
    }

    void paint(void *renderer, const Rect &base, const Color &color) {
        if (!canvas || !canvas->isVisible() || base.left != 0 || base.top != 0 ||
            base.right <= 0 || base.bottom <= 0 || !rgb(color, 40, 40, 46)) return;
        if (changeToDraw.isValid()) {
            logEvent("lane-color.fairlight.change-to-draw",
                {{"elapsed_ms", changeToDraw.nsecsElapsed() / 1000000.0}});
            changeToDraw.invalidate();
        }
        if (!logged && !tiles.isEmpty()) {
            logged = true;
            logEvent("lane-color.fairlight.native-draw", {{"tracks", tiles.size()}});
        }
        const auto &api = state().api;
        for (const auto &tile : tiles) {
            const auto &bounds = tile.bounds;
            const float bottom = qMin(float(bounds.y() + bounds.height()), base.bottom);
            if (bottom <= bounds.y()) continue;
            const float right = qMin(float(bounds.width()), base.right);
            const Rect destination{0, float(bounds.y()), right, bottom};
            const Rect source{0, 0, right, bottom - bounds.y()};
            api.draw(renderer, destination, tile.pixmap, source, false);
        }
    }
};
} // namespace Unbound
