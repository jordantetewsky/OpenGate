// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolorpaint.h"
#include "fairlightgraphics.h"
#include "fairlightcontrolspaint.h"
#include "fairlightclipspaint.h"
#include "fairlightmixerpaint.h"
#include <QStyle>
#include <QMouseEvent>
#include <QTimer>

namespace Unbound {
// Project native track rows onto the Fairlight canvas and composite their
// cached images in the native background pass, behind the clips and grid.
class WindowsFairlightTimelinePaint final : public QObject {
  public:
    explicit WindowsFairlightTimelinePaint(QObject *parent) : QObject(parent) {
        qApp->installEventFilter(this);
        if (auto activity = NativeCommandActivity::shared())
            activity->subscribe(this, [this](const QString &reason) {
                if (reason.contains("clip-color.") || reason.contains("native-history") ||
                    reason.contains("editUndo") || reason.contains("editRedo")) clipPaint.historyChanged();
                refreshSoon();
            });
        refreshSoon();
    }

    ~WindowsFairlightTimelinePaint() override {
        if (binding().owner == this) binding().owner = nullptr;
    }

    void present(const LaneColorMetadata::Assignments &assignments) { prepare(&assignments); }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        switch (event->type()) {
        case QEvent::MouseMove:
            // Native track-height changes can happen within the controls' own
            // renderer without resizing a QWidget. Sample after the input turn.
            if ((object == controls || object == canvas) &&
                static_cast<QMouseEvent *>(event)->buttons().testFlag(Qt::LeftButton))
                refreshSoon();
            break;
        case QEvent::Show: case QEvent::Hide: case QEvent::Resize:
        case QEvent::Wheel: case QEvent::MouseButtonRelease: case QEvent::KeyRelease:
            if (const auto widget = qobject_cast<QWidget *>(object);
                widget && (widget->objectName() == "WStackPage_Audio" ||
                            widget == canvas || widget == controls || widget->inherits("UiMixerGraphicsView") ||
                            widget->objectName() == "WStackPage_Conform" || (page && page->isAncestorOf(widget))))
                refreshSoon();
            break;
        default: break;
        }
        return false;
    }

  private:
    using Rect = WindowsFairlightGraphics::Rect;
    using Color = WindowsFairlightGraphics::Color;
    struct Tile {
        QJsonObject appearance;
        QRect bounds, visible;
        std::shared_ptr<WindowsFairlightGraphics::Pixmap> pixmap;
    };
    struct Binding {
        WindowsFairlightGraphics::Api api;
        WindowsFairlightTimelinePaint *owner = nullptr;
        WindowsNativeImageIdentity::FairlightImage lane;
    };

    static Binding &binding() {
        static auto *value = new Binding;
        return *value;
    }

    QPointer<QWidget> page, canvas, controls;
    QPointer<QObject> sequence;
    QHash<QString, Tile> tiles;
    WindowsFairlightGraphics::Slot fillSlot;
    LaneColorPaint raster;
    WindowsFairlightGraphics::PainterPass painterPass;
    WindowsFairlightControlsPaint header{painterPass};
    WindowsFairlightMixerPaint mixer{painterPass};
    WindowsFairlightClipsPaint clipPaint;
    int scrollbarExtent = 0;
    bool pending = false;

    static __declspec(noinline) void draw(void *renderer, const Rect &rect, const Color &color) {
        const auto caller = quintptr(_ReturnAddress());
        auto &state = binding();
        state.api.fill(renderer, rect, color);
        if (!qApp || QThread::currentThread() != qApp->thread() || !state.owner || color.alpha != 1) return;
        // The verified background and selection call sites are shared by both themes.
        if (caller == state.lane.base + state.lane.profile->laneBackground && rect.top == 0)
            state.owner->composite(renderer, rect, false);
        else if (caller == state.lane.base + state.lane.profile->selectionBackground)
            state.owner->composite(renderer, rect, true);
    }

    bool attach(WindowsNativeImageIdentity::FairlightImage lane) {
        auto &state = binding();
        if (!lane || (state.owner && state.owner != this)) return false;
        if (!state.api.fill) state.api = WindowsFairlightGraphics::Api::load();
        if (!state.api.fill || !state.api.draw || !state.api.create || !state.api.destroy ||
            !fillSlot.attach(lane.base + lane.profile->fillRenderer, quintptr(state.api.fill), quintptr(draw))) return false;
        state.lane = lane;
        state.owner = this;
        return true;
    }

    static QWidget *audioPage() {
        for (auto window : QApplication::topLevelWidgets())
            if (window->objectName() == "UiMainWindow")
                if (auto audio = window->findChild<QWidget *>("WStackPage_Audio"); audio && audio->isVisible())
                    return audio;
        return nullptr;
    }

    static bool isCanvas(QWidget *widget, WindowsNativeImageIdentity::FairlightImage lane) {
        quintptr table = 0;
        return widget && lane && WindowsNativeEditTrackIdentity::read(quintptr(widget), 0, table) &&
            table == lane.base + lane.profile->canvas;
    }

    void invalidate(WindowsNativeImageIdentity::FairlightImage lane) {
        quint8 dirty = 0;
        if (!isCanvas(canvas, lane) || !canvas->isVisible() ||
            !WindowsNativeEditTrackIdentity::read(quintptr(canvas.data()), lane.profile->dirty, dirty) || dirty > 1) return;
        // The native frame builder consumes this byte before rebuilding its
        // background framebuffer. QWidget::update alone can reuse that buffer.
        _InterlockedExchange8(reinterpret_cast<volatile CHAR *>(quintptr(canvas.data()) + lane.profile->dirty), 1);
        canvas->update();
    }

    void refreshSoon() {
        if (pending) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            prepare(nullptr);
        });
    }

    void prepare(const LaneColorMetadata::Assignments *provided) {
        const auto lane = WindowsNativeImageIdentity::fairlight();
        const auto image = lane.base;
        const auto oldCanvas = canvas;
        page = image ? audioPage() : nullptr;
        canvas = page ? page->findChild<QWidget *>("FL Timeline") : nullptr;
        controls = page ? page->findChild<QWidget *>("FL TrackControls") : nullptr;
        const auto active = image ? WindowsNativeTimelineIdentity::activeSequence() : QPointer<QObject>{};
        const bool geometryChanged = canvas != oldCanvas || active != sequence;
        sequence = active;
        const auto clipImage = WindowsNativeFairlightRows::imageBase();
        clipPaint.present(clipImage && isCanvas(canvas, lane) && sequence ? canvas.data() : nullptr,
                          clipImage, geometryChanged);

        LaneColorMetadata::Assignments stored;
        if (!provided) {
            const auto owner = WindowsNativeTimelineIdentity::inspectSequence(sequence);
            LaneColorMetadata metadata([owner] { return WindowsNativeLaneDocument::manifest(owner); }, {});
            stored = metadata.snapshot().value_or(LaneColorMetadata::Assignments{});
            provided = &stored;
        }
        mixer.present(image, sequence, *provided);
        if (!isCanvas(canvas, lane) || !canvas->isVisible() || !sequence || !controls) {
            header.present(nullptr, image, {});
            tiles.clear();
            return;
        }
        const bool canPaintTimeline = !provided->isEmpty() && attach(lane);

        QHash<QString, Tile> next;
        QHash<int, QPair<QRect, LaneColor>> headers;
        bool changed = geometryChanged && !tiles.isEmpty();
        if (!provided->isEmpty()) {
            const auto rows = WindowsNativeFairlightRows::snapshot(controls);
            const auto top = canvas->mapFromGlobal(controls->mapToGlobal(QPoint{})).y();
            const QRect canvasBounds = canvas->rect().intersected(QRect(0, top, canvas->width(), canvas->height() - top));
            scrollbarExtent = canvas->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, canvas);
            if (rows) for (const auto &row : *rows) {
                if (row.bounds.isEmpty()) continue;
                const auto key = row.busKey.isEmpty() ? WindowsFairlightLaneColors::audioTrack(sequence, row.audioIndex).key()
                                                       : row.busKey;
                const auto lane = provided->constFind(key);
                if (lane == provided->cend()) continue;
                headers.insert(row.bounds.top(), qMakePair(row.bounds, *lane));
                if (!canPaintTimeline || lane->opacity <= 0) continue;
                const QRect bounds(0, top + row.bounds.y(), canvas->width(), row.bounds.height());
                const auto visible = bounds.intersected(canvasBounds);
                if (visible.isEmpty() || qint64(visible.width()) * visible.height() > 2 * 1024 * 1024) continue;
                const auto appearance = lane->json();
                const auto cached = tiles.constFind(key);
                if (!geometryChanged && cached != tiles.cend() && cached->appearance == appearance && cached->bounds == bounds && cached->visible == visible) {
                    next.insert(key, *cached);
                    continue;
                }
                QImage tile(visible.size(), QImage::Format_ARGB32_Premultiplied);
                if (tile.isNull()) continue;
                tile.fill(Qt::transparent);
                {
                    QPainter painter(&tile);
                    painter.translate(-visible.topLeft());
                    raster.draw(painter, bounds, visible, *lane);
                }
                if (auto pixmap = binding().api.image(tile)) {
                    changed = true;
                    next.insert(key, {appearance, bounds, visible, std::move(pixmap)});
                }
            }
        }
        header.present(controls, image, headers);
        changed |= tiles.size() != next.size();
        tiles = std::move(next);
        if (changed) invalidate(lane);
    }

    void composite(void *renderer, const Rect &rect, bool selection) const {
        if (!canvas || !canvas->isVisible() || rect.left != 0 || rect.right <= 0 ||
            qAbs(canvas->width() - rect.right) > scrollbarExtent + 2 ||
            (!selection && qAbs(canvas->height() - rect.bottom) > scrollbarExtent + 2)) return;
        for (const auto &tile : tiles) {
            const auto destination = QRectF(tile.visible).intersected(rect.qt());
            if (destination.isEmpty()) continue;
            binding().api.draw(renderer, Rect::from(destination), tile.pixmap->storage.data(),
                               Rect::from(destination.translated(-tile.visible.topLeft())), false);
        }
    }
};
} // namespace Unbound
