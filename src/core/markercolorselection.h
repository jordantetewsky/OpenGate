// SPDX-License-Identifier: MIT
#pragma once
#include "markercolorcommands.h"
#include "clipcolorarc.h"
#include "clipcolorfallback.h"
#include "colorpresetmenu.h"
#include "pagecontext.h"
#include "panelcommandcontext.h"
#include "timelinecontentviewport.h"

namespace Unbound {
// The marker target only borrows the current timeline and native actions.
// Browsing never creates a marker or changes the clip selection.
struct MarkerColorSelection {
    QPointer<QWidget> surface;
    QPointer<QWidget> focus;
    QString page,command;
    MarkerColorCommands commands;
    std::function<bool(const MarkerColorSelection &,const ClipColorArc::Swatch &)> commit{};
    std::function<void(const MarkerColorSelection &,const ColorPreset *)> preview{};
    std::function<std::optional<int>(QWidget *)> playhead{};
    std::function<std::optional<ColorPreset>(QWidget *)> currentPaint{};
    bool editAfterCommit=false;
    static QWidget *timeline(QWidget *focus, const QString &page) {
        if(page!="edit" && page!="fairlight")return nullptr;
        const auto target=PanelCommandContext::capture(focus,page=="edit"
            ? QStringList{"frameConformTimelines","frameEditTimelinesContainer","m_TiTimelineView","openGateTimelineContentLayer"}
            : QStringList{"FL Timeline"});
        if(!target.surface)return nullptr;
        if(page=="edit") {
            if(auto *view=qobject_cast<QGraphicsView *>(target.surface.data()))
                return TimelineContentViewport::displayFor(view);
            if(auto *layer=target.surface->findChild<QWidget *>("openGateTimelineContentLayer"))
                if(layer->isVisible())return layer;
        }
        return target.surface;
    }
    bool valid() const {
        return surface && surface->isVisible() && focus && focus==QApplication::focusWidget() &&
            !textEditor(focus) && !QApplication::activeModalWidget() && !QApplication::activePopupWidget() &&
            currentWorkspacePage(resolveMainWindow())==page && timeline(focus,page)==surface;
    }
    QRect area() const {
        if(auto *viewport=dynamic_cast<TimelineContentViewport *>(surface->parentWidget()))
            return viewport->visibleTracks();
        return surface->rect();
    }
    QVector<ClipColorArc::Swatch> swatches(const ColorPalette &palette) const {
        const auto colors=commands.colors();
        QVector<ClipColorArc::Swatch> result;
        if(colors.isEmpty())return result;
        for(const auto &entry:colors) {
            result.append({MarkerColorCommands::stockPreset(entry.first,QColor(entry.second)),"Resolve",entry.first});
        }
        const auto &state=palette.state();
        QVector<ClipColorArc::Swatch> gradients;
        QString category;
        ColorPresetMenu::addCategoryRows(state.categories,state.presets,state.presets.size(),
            [&](const QString &name){category=name;},[&](int i){
                const auto &paint=state.presets[i];
                if(!paint.opaque())return;
                auto &group=paint.stops.isEmpty()?result:gradients;
                group.append({paint,category,ClipColorFallback::nearest(paint,colors)});
            });
        // The arc wraps at the first native swatch. Keep gradients together
        // on its left so the initial view exposes both kinds of paint.
        result+=gradients;
        return result;
    }
};
}
