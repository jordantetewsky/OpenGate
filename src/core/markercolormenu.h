// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"
#include "colorpresetmenu.h"
#include "clipcolorfallback.h"

namespace Unbound {
// Extend Resolve's placement menu and the existing marker's context menu.
class MarkerColorMenu {
public:
    explicit MarkerColorMenu(QObject *owner):rows(owner,"marker-color.preset.","openGateMarkerColor_") {}
    using Place = std::function<void(QAction &,const ColorPreset &,const QString &)>;
    void preparePalette(QMenu &menu,ColorPalette &palette,const QString &selected,
                        std::function<void(const ColorPreset &)> choose) {
        rows.prepare(&menu,palette,selected,[](const ColorPreset &paint){return paint.opaque();},
            [&palette,choose](const QString &id) {
                const auto *paint=palette.find(id);
                if(paint && paint->opaque())choose(*paint);
            },true);
        for(auto *action:menu.actions())
            if(action->property("openGateCommandId").isValid())action->setToolTip("Apply to this marker");
    }
    void prepareAdd(QMenu &menu,ColorPalette &palette,Place place) {
        const auto title=menu.menuAction()->text().section('\t',0,0).remove('&').trimmed();
        const auto items=menu.actions();
        if(items.size()<2)return;
        bool identified=title=="Add Marker";
        for(auto *action:items)
            if(action->objectName().startsWith("markAddMarker") ||
               action->objectName().startsWith("Context_markerColor"))identified=true;
        if(!identified && items.size()<int(MarkerColorCommands::stock().size()))return;
        QHash<QString,QPointer<QAction>> actions;
        MarkerColorCommands::References references;
        for(const auto &entry:MarkerColorCommands::stock()) {
            for(auto *action:items) {
                if(action->menu() || action->property("openGateCommandId").isValid())continue;
                const auto name=action->objectName();
                const auto label=action->text().section('\t',0,0).remove('&').trimmed();
                if(name!=MarkerColorCommands::id(entry.first) && name!="Context_markerColor"+entry.first &&
                   label!=entry.first)continue;
                if(action->isEnabled() && action->isVisible()) {
                    actions.insert(entry.first,action);
                    references.append(entry);
                }
                break;
            }
        }
        if(actions.size()<2 || (!identified && actions.size()!=MarkerColorCommands::stock().size()) ||
           palette.state().presets.isEmpty()) {
            rows.hide(&menu);
            return;
        }
        rows.prepare(&menu,palette,{},[](const ColorPreset &paint){return paint.opaque();},
            [&palette,actions,references,place](const QString &id) {
                const auto *paint=palette.find(id);
                if(!paint || !paint->opaque())return;
                const auto color=ClipColorFallback::nearest(*paint,references);
                const auto action=actions.value(color);
                if(action && action->isEnabled())place(*action,*paint,color);
            },true);
        for(auto *action:menu.actions())
            if(action->property("openGateCommandId").toString().startsWith("marker-color.preset."))
                action->setToolTip("Add a marker with this color");
    }
    void prepare(QMenu &parent,ColorPalette &palette,MarkerPaintStore &store,const MarkerProjection &marker,
                 std::function<bool()> current) {
        for(auto *action:parent.actions())
            if(action->objectName()=="openGateMarkerColors")return;
        auto *menu=parent.addMenu("Marker Color");
        menu->menuAction()->setObjectName("openGateMarkerColors");
        menu->setProperty("unboundOwnMenu",true);
        QObject::connect(&parent,&QMenu::aboutToHide,menu,&QObject::deleteLater);
        const auto *record=store.find(marker.anchor,marker.native);
        const auto selected=record?record->paint.id:"resolve-marker-"+marker.native.toLower();
        menu->addSection("Resolve");
        for(const auto &entry:MarkerColorCommands::stock()) {
            const auto paint=MarkerColorCommands::stockPreset(entry.first,QColor(entry.second));
            auto *action=IsolatedNativeAction::create(entry.first,menu,[&store,marker,current,paint]{
                if(current())store.recolor(marker.anchor,paint,marker.native,paint.name);
            });
            action->setCheckable(true);
            action->setChecked(selected==paint.id);
            action->setObjectName("openGateMarkerStock_"+entry.first);
            menu->addAction(action);
            new MenuActionColorSwatch(menu,action,paint);
        }
        preparePalette(*menu,palette,selected,
            [&store,marker,current](const ColorPreset &paint) {
                if(!current())return;
                store.recolor(marker.anchor,paint,marker.native,ClipColorFallback::nearest(paint,MarkerColorCommands::stock()));
            });
        menu->addSeparator();
        auto *reset=menu->addAction("Use Resolve Color");
        reset->setEnabled(record && !record->usesNativeHead());
        QObject::connect(reset,&QAction::triggered,menu,[&store,marker,current]{
            if(!current())return;
            const auto *saved=store.find(marker.anchor,marker.native);
            if(!saved)return;
            const auto native=marker.native.isEmpty()?saved->native:marker.native;
            const auto paint=MarkerColorCommands::reference(native).value_or(MarkerColorCommands::unknown());
            store.recolor(marker.anchor,paint,native,native);
        });
    }
private:
    ColorPresetMenu rows;
};
}
