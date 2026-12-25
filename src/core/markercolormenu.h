// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"
#include "colorpresetmenu.h"
#include "clipcolorfallback.h"

namespace Unbound {
// Recolor the clicked marker in place. A ruler menu can open far away from
// the playhead, so its actions never dispatch Resolve's Add Marker command.
class MarkerColorMenu {
public:
    explicit MarkerColorMenu(QObject *owner):rows(owner,"marker-color.preset.","openGateMarkerColor_") {}
    void prepare(QMenu &parent,ColorPalette &palette,MarkerPaintStore &store,const MarkerProjection &marker,
                 std::function<bool()> current) {
        for(auto *action:parent.actions())
            if(action->objectName()=="openGateMarkerColors")return;
        auto *menu=parent.addMenu("Marker Color");
        menu->menuAction()->setObjectName("openGateMarkerColors");
        menu->setProperty("unboundOwnMenu",true);
        QObject::connect(&parent,&QMenu::aboutToHide,menu,&QObject::deleteLater);
        const auto *record=store.find(marker.anchor,marker.native);
        const auto selected=record?record->paint.id:QString{};
        const auto original=marker.native.isEmpty() && record?record->native:marker.native;
        rows.prepare(menu,palette,selected,[](const ColorPreset &paint){return paint.opaque();},
            [&palette,&store,anchor=marker.anchor,original,current](const QString &id) {
                if(!current())return;
                const auto *paint=palette.find(id);
                if(!paint)return;
                const auto color=original.isEmpty()?ClipColorFallback::nearest(*paint,MarkerColorCommands::stock()):original;
                store.assign(anchor,paint,color);
            },true);
        for(auto *action:menu->actions())
            if(action->property("openGateCommandId").isValid())action->setToolTip("Apply to this marker");
        menu->addSeparator();
        auto *reset=menu->addAction("Use Resolve Color");
        reset->setEnabled(record && !record->paint.id.startsWith("resolve-marker-"));
        QObject::connect(reset,&QAction::triggered,menu,[&store,anchor=marker.anchor,current]{
            if(current())store.assign(anchor,nullptr,{});
        });
    }
private:
    ColorPresetMenu rows;
};
}
