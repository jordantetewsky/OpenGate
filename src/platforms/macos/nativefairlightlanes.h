// SPDX-License-Identifier: MIT
#pragma once

#include "nativefairlightlaneheaders.h"
#include "nativefairlightlanepaint.h"
#include "nativemixerlanetint.h"

namespace Unbound {
// Wire the native Fairlight rows, paint surfaces and shared lane commands.
class MacNativeFairlightLanes : public QObject {
public:
    MacNativeFairlightLanes(QObject *parent, MacNativeFairlightLaneHeaders::CreateControls create,
                          std::function<bool()> enabled, std::function<void()> refreshEdit)
        : QObject(parent) {
        paint = new MacNativeFairlightLanePaint(this, enabled);
        mixer = new MacNativeMixerLaneTint(this, enabled);
        headers = new MacNativeFairlightLaneHeaders(this, std::move(create), std::move(enabled),
            [self = QPointer<MacNativeFairlightLanes>(this), refreshEdit = std::move(refreshEdit)] {
                if (!self) return;
                self->refreshPaint();
                if (refreshEdit) refreshEdit();
            }, presentation(),
            [paint = paint](QWidget *surface, QVector<MacNativeFairlightHeaderArtwork::Row> rows) {
                if (paint) paint->presentHeaderControls(surface, std::move(rows));
            });
    }

    void documentChanged() {
        if (headers) headers->documentChanged();
    }

    std::optional<TimelineLaneCommands::Context> resolve(QWidget &origin, QPoint point) {
        return MacNativeFairlightLaneContext::resolve(origin, point,
            [self = QPointer<MacNativeFairlightLanes>(this)] {
                if (self) self->documentChanged();
            }, presentation());
    }

private:
    QPointer<MacNativeFairlightLanePaint> paint;
    QPointer<MacNativeMixerLaneTint> mixer;
    QPointer<MacNativeFairlightLaneHeaders> headers;

    void refreshPaint() {
        if (paint) paint->refresh(true);
        if (mixer) mixer->refresh();
    }

    TimelineLaneCommands::Present presentation() const {
        return [paint = paint, mixer = mixer](const LaneColorMetadata::Assignments &assignments) {
            if (paint) paint->present(assignments);
            if (mixer) mixer->present(assignments);
        };
    }
};
} // namespace Unbound
