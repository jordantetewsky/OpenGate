// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightheadercontrolsurface.h"
#include "nativefairlightlanecontext.h"
#include <QTimer>

namespace Unbound {
// Position the shared controls in the free area of Fairlight audio headers.
// Resolve owns the row layout and selection.
class MacNativeFairlightLaneHeaders : public QObject {
  public:
    using CreateControls = std::function<LaneColorMenu *(QWidget &, const TimelineLaneCommands::Context &)>;
    MacNativeFairlightLaneHeaders(QObject *parent, CreateControls create,
                                 std::function<bool()> enabled, std::function<void()> refreshPaint,
                                 TimelineLaneCommands::Present present)
        : QObject(parent), create(std::move(create)), enabled(std::move(enabled)),
          refreshPaint(std::move(refreshPaint)), present(std::move(present)) {
        qApp->installEventFilter(this);
        for (auto window : QApplication::topLevelWidgets())
            for (auto widget : window->findChildren<QWidget *>("FL TrackControls"))
                if (widget->isVisible()) observe(widget);
    }

    void documentChanged() {
        if (refreshPaint) refreshPaint();
        reload = true;
        schedule();
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        switch (event->type()) {
        case QEvent::Show:
        case QEvent::Resize: {
            const auto widget = qobject_cast<QWidget *>(object);
            if (widget && widget->objectName() == "FL TrackControls" &&
                widget->inherits("UiFLGLViewAdaptor")) observe(widget);
            break;
        }
        case QEvent::Paint:
            // Resolve can commit row geometry during a later native paint,
            // after the wheel event or resize drag has already returned.
            if (object == surface) schedule();
            break;
        case QEvent::MouseButtonRelease:
        case QEvent::Wheel:
        case QEvent::KeyRelease:
            if (surface && surface->isVisible() && page) {
                const auto widget = qobject_cast<QWidget *>(object);
                if (widget && (widget == page || page->isAncestorOf(widget))) schedule();
            }
            break;
        default: break;
        }
        return false;
    }

  private:
    struct Header {
        QPointer<MacNativeFairlightHeaderControlSurface> host;
        QPointer<LaneColorMenu> control;
        QVector<int> selectedAudio;
        QVector<MacNativeFairlightBusIdentity::Channel> selectedBuses;
        std::uintptr_t track = 0;
    };
    CreateControls create;
    std::function<bool()> enabled;
    std::function<void()> refreshPaint;
    TimelineLaneCommands::Present present;
    QPointer<QWidget> surface, page;
    QPointer<QObject> sequence;
    QHash<std::uintptr_t, Header> headers;
    bool pending = false, reload = true;

    static void remove(Header &header) {
        if (header.host) {
            header.host->hide();
            header.host->deleteLater();
        }
        header = {};
    }

    void clear() {
        for (auto &header : headers) remove(header);
        headers.clear();
    }

    void observe(QWidget *widget) {
        if (surface != widget) {
            clear();
            surface = widget;
            auto ancestor = widget->parentWidget();
            while (ancestor && ancestor->objectName() != "WStackPage_Audio") ancestor = ancestor->parentWidget();
            page = ancestor;
        }
        schedule();
    }

    void schedule() {
        if (pending || !surface || !surface->isVisible()) return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            update();
        });
    }

    void update() {
        const auto activeSequence = MacNativeActiveTimeline::sequence();
        const auto rows = enabled() ? MacNativeFairlightTrackSelection::read(surface) : std::nullopt;
        if (sequence != activeSequence || !rows) clear();
        sequence = activeSequence;
        if (!surface || !rows || !sequence) return;

        QSet<std::uintptr_t> visible;
        for (const auto &row : *rows) {
            if ((!row.busChannel && row.audioIndex < 0) || row.bounds.isEmpty()) continue;
            // Reserve the clip count on audio tracks and the full Loudness
            // History section on buses. These offsets are local to the row.
            constexpr int belowClipCount = 108;
            constexpr int belowLoudnessHistory = 212;
            const int top = row.busChannel ? belowLoudnessHistory : belowClipCount;
            const auto free = row.bounds.adjusted(26, top, -43, -6);
            const QRect minimumArea(free.topLeft(), QSize(free.width(), 48));
            if (free.width() < 128 || !free.contains(minimumArea) || !surface->rect().contains(minimumArea))
                continue;
            QVector<int> targets;
            QVector<MacNativeFairlightBusIdentity::Channel> buses;
            if (row.busChannel) {
                for (const auto &target : *rows)
                    if (target.busChannel && (target.track == row.track || (row.selected && target.selected)))
                        buses.append(*target.busChannel);
            } else {
                targets = MacNativeFairlightLaneContext::targetIndices(*rows, row);
            }
            auto &header = headers[row.track];
            if (header.selectedAudio != targets || header.selectedBuses != buses || header.track != row.track)
                remove(header);
            if (!header.host || !header.control) {
                remove(header);
                const auto refresh = [self = QPointer<MacNativeFairlightLaneHeaders>(this)] {
                    if (self) self->documentChanged();
                };
                auto context = row.busChannel
                    ? MacNativeFairlightLaneContext::forBus(surface, sequence, *rows, row, refresh, present, true)
                    : MacNativeFairlightLaneContext::forTrack(surface, sequence, targets,
                        row.audioIndex, refresh, present, true);
                if (!context) continue;
                auto host = new MacNativeFairlightHeaderControlSurface(*surface);
                auto controls = create(*host, *context);
                if (!controls) {
                    delete host;
                    continue;
                }
                host->attach(*controls);
                header = {host, controls, targets, buses, row.track};
            }
            const auto minimum = header.control->minimumSizeHint();
            const QRect bounds(free.topLeft(), QSize(free.width(), minimum.height()));
            if (minimum.width() > free.width() || !free.contains(bounds) || !surface->rect().contains(bounds))
                continue;
            visible.insert(row.track);
            if (reload) header.control->reload();
            if (header.host->geometry() != bounds) header.host->setGeometry(bounds);
            if (header.host->isHidden()) {
                header.host->raise();
                header.host->show();
            }
        }
        for (auto it = headers.begin(); it != headers.end();) {
            if (visible.contains(it.key())) ++it;
            else {
                remove(it.value());
                it = headers.erase(it);
            }
        }
        reload = false;
    }
};
} // namespace Unbound
