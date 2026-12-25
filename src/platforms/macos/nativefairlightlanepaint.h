// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolorpaint.h"
#include "nativeactivetimeline.h"
#include "nativecolorprofilediagnostics.h"
#include "nativedocumenttrackidentity.h"
#include "nativefairlightclipfill.h"
#include "nativefairlightdrawing.h"
#include "nativefairlightmarkerprojection.h"
#include "nativefairlightlanetiles.h"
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
#include <QMouseEvent>
#include <QTimer>
#include <utility>

namespace Unbound {
// Prepare lane textures from the shared document record and submit them during
// Fairlight's native timeline background draw, before the clip and grid passes.
class MacNativeFairlightLanePaint : public QObject {
  public:
    MacNativeFairlightLanePaint(QObject *parent, std::function<bool()> enabled)
        : QObject(parent), enabled(std::move(enabled)) {
        if (auto display = ColorDisplaySettings::shared())
            display->subscribe(this, [this](bool) { refresh(true); });
        qApp->installEventFilter(this);
        activityToken = NativeCommandActivity::shared()->subscribe(this, [this](const QString &source) {
            if (page && page->isVisible() && source.contains("clip-color")) refresh(true);
        });
        refresh();
    }

    ~MacNativeFairlightLanePaint() override {
        if (auto activity = NativeCommandActivity::existing()) activity->unsubscribe(activityToken);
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

    void presentHeaderControls(QWidget *surface, QVector<MacNativeFairlightHeaderArtwork::Row> rows) {
        headerTint.presentControls(surface, std::move(rows));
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
            if (object == controls && !paints.isEmpty()) refreshAfterControlsPaint();
            if (auto widget=qobject_cast<QWidget *>(object)) {
                const auto name=widget->objectName();
                if (name=="WStackPage_Audio" || name=="FL TrackControls" ||
                    name=="timelineGLFrame" || widget==canvas) refresh(true);
            }
            break;
        case QEvent::Paint:
            if (object == controls && !paints.isEmpty()) refreshAfterControlsPaint();
            break;
        case QEvent::MouseMove:
            if (static_cast<QMouseEvent *>(event)->buttons() == Qt::NoButton) break;
            [[fallthrough]];
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::LayoutRequest:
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
    QPointer<QWidget> page, canvas, controls;
    QPointer<QObject> sequence;
    QPointer<QObject> projectedSequence;
    std::optional<LaneColorMetadata::Assignments> projection;
    MacNativeFairlightLaneTiles tiles;
    LaneColorMetadata::Assignments paints;
    NativePointerLease lease;
    MacNativeColorDiagnostics::Fairlight diagnostics;
    MacNativeFairlightDrawing::ClipScope clipScope;
    MacNativeFairlightClipFill clipFill;
    MacNativeFairlightHeaderTint headerTint;
    QSize canvasSize;
    int scrollbarExtent = 0;
    bool pending = false, logged = false, loggedClip = false;
    unsigned clipSamples = 0;
    quint64 activityToken = 0;
    bool reportedUnavailable = false;
    bool invalidateOnRefresh = false, redrawPending = false, headerRefreshPending = false;
    bool rowGeometryReady = false, controlsPaintPending = false;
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
        // These call sites identify the Fairlight fills. Their RGB values
        // vary with Resolve's interface palette.
        if (auto owner = binding.owner) {
            if (caller == binding.renderer.slide + binding.renderer.laneFill && radius == 0)
                owner->paint(renderer, *rects, fill);
            else if (caller == binding.renderer.slide + binding.renderer.selectionFill && radius == 0)
                owner->paintSelection(renderer, *rects, fill);
            else if (binding.renderer.clipPaint && caller == binding.renderer.slide + binding.renderer.clipPaint->fill &&
                     MacNativeFairlightDrawing::ClipScope::clip())
                owner->paintClip(renderer, *rects, radius, std::uintptr_t(__builtin_frame_address(0)));

        }
    }

    bool attach() {
        if (lease.hasLease()) return true;
        const auto fairlight = MacNativeFairlightLaneBinding::resolve();
        const auto api = MacNativeFairlightPixmap::api();
        if (!fairlight || !api.available()) {
            if (!reportedUnavailable) {
                logEvent("lane-color.fairlight.binding-unavailable",
                         {{"renderer", bool(fairlight)}, {"graphics", api.available()}});
                reportedUnavailable = true;
            }
            return false;
        }
        reportedUnavailable = false;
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
                     {{"attached", clipScope.attach(*fairlight)}});
        else
            logEvent("clip-color.fairlight.binding-unavailable");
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
        const auto audio = audioPage();
        page = audio && enabled() ? audio : nullptr;
        const auto previousCanvas = canvas;
        canvas = MacNativeFairlightDrawing::timelineView(page);
        const bool entering = canvas && canvas != previousCanvas;
        const auto nextControls = page ? page->findChild<QWidget *>("FL TrackControls") : nullptr;
        const auto active = MacNativeActiveTimeline::sequence();
        clipFill.invalidate();
        const bool hadTiles = !tiles.isEmpty();
        if (canvas != previousCanvas || !canvas || controls != nextControls || sequence != active) {
            tiles.clear();
            canvasSize = {};
            rowGeometryReady = false;
        }
        controls = nextControls;
        sequence = active;
        if (!audio) diagnostics.reset();
        if (entering || !audio) {
            logged=false;
            loggedClip=false;
            clipSamples=0;
        }
        if (canvas && sequence) {
            attach();
            updateCanvasGeometry();
        }
        if (!canvas || !controls || !sequence) {
            paints.clear();
            headerTint.present(nullptr, {});
            if (audio) diagnostics.report(bool(page),bool(canvas),bool(controls),bool(sequence),
                                          lease.hasLease(),clipScope.attached(),"pending",0,false);
            if (canvas && sequence && (entering || invalidate)) invalidateTimeline(false);
            return;
        }

        QString status;
        const auto current = [this, active] { return canvas && canvas->isVisible() && sequence == active &&
            MacNativeActiveTimeline::sequence() == active; };
        auto stored = std::exchange(projection, std::nullopt);
        if (projectedSequence != active || !stored) {
            const auto record = MacNativeTimelineLaneRecord::inspect(active, status, current);
            stored = record && record->manifest
                ? LaneColorMetadata([record, active, current] {
                    return MacNativeLaneHandoff::read(active, *record, current);
                }, {}).snapshot() : std::nullopt;
        }
        paints = stored.value_or(LaneColorMetadata::Assignments{});
        if (status.isEmpty()) status="projection";
        if (paints.isEmpty()) {
            diagnostics.report(true,true,true,true,lease.hasLease(),clipScope.attached(),status,0,false);
            tiles.clear();
            rowGeometryReady = false;
            headerTint.present(controls, {});
            if (invalidate || hadTiles || entering) invalidateTimeline(hadTiles);
            return;
        }

        const auto changed = syncGeometry();
        diagnostics.report(true,true,true,true,lease.hasLease(),clipScope.attached(),
                           status,paints.size(),changed.has_value());
        if (!changed) return;
        headerTint.present(controls, tiles.headers());
        if (invalidate || *changed || entering) invalidateTimeline(*changed);
    }

    void updateCanvasGeometry() {
        if (canvasSize == canvas->size()) return;
        canvasSize = canvas->size();
        scrollbarExtent = canvas->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, canvas);
    }

    std::optional<bool> syncGeometry() {
        if (!canvas || !controls || !sequence) return {};
        updateCanvasGeometry();
        const auto changed = tiles.sync(canvas, controls, sequence, paints);
        rowGeometryReady = changed.has_value();
        return changed;
    }

    void refreshAfterControlsPaint() {
        if (controlsPaintPending) return;
        controlsPaintPending = true;
        QTimer::singleShot(0, this, [this] {
            controlsPaintPending = false;
            if (!controls || !controls->isVisible() || paints.isEmpty() ||
                sequence != MacNativeActiveTimeline::sequence()) return;
            const auto changed = syncGeometry();
            if (!changed || !*changed) return;
            headerTint.present(controls, tiles.headers());
            invalidateTimeline(true);
        });
    }

    void refreshHeaderAfterDraw() {
        if (headerRefreshPending) return;
        headerRefreshPending = true;
        QTimer::singleShot(0, this, [this] {
            headerRefreshPending = false;
            headerTint.present(controls, tiles.headers());
        });
    }

    void paintClip(void *renderer, const Rect &rect, int radius, std::uintptr_t frame) {
        NativeFairlightMarkerProjection::clip(rect);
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

    void paintSelection(void *renderer, const Rect &selection, const Color &color) {
        // The native highlight is still the base of the selected lane. Reapply
        // the lane material within that fill while the foreground is undrawn.
        if (!rowGeometryReady || !canvas || !canvas->isVisible() || color.alpha != 1 ||
            selection.left != 0 || selection.right > canvasSize.width() ||
            canvasSize.width() - selection.right > scrollbarExtent + 2) return;
        const auto &api = state().api;
        for (const auto &tile : tiles.current()) {
            const auto &bounds = tile.visible;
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
            base.right <= 0 || base.bottom <= 0 || color.alpha != 1 || paints.isEmpty() ||
            sequence != MacNativeActiveTimeline::sequence()) return;
        // Resize and scrolling can update the row model after the Qt input
        // event. Use the layout for this native background pass.
        const auto changed = syncGeometry();
        if (!changed) return;
        if (*changed) refreshHeaderAfterDraw();
        if (changeToDraw.isValid()) {
            logEvent("lane-color.fairlight.change-to-draw",
                {{"elapsed_ms", changeToDraw.nsecsElapsed() / 1000000.0}});
            changeToDraw.invalidate();
        }
        if (!logged && !tiles.isEmpty()) {
            logged = true;
            logEvent("lane-color.fairlight.native-draw", {{"tracks", tiles.current().size()}});
        }
        const auto &api = state().api;
        for (const auto &tile : tiles.current()) {
            const auto &bounds = tile.visible;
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
