// SPDX-License-Identifier: MIT
#pragma once
#include "colordisplaysettings.h"
#include "markerpaintstore.h"
#include "markercolorcommands.h"
#include <QActionGroup>
#include <QMenu>

namespace Unbound {
// Both native menu entry points use the same independent inherited settings.
class MarkerLineMenu {
public:
    static void global(QMenu &parent,ColorDisplaySettings &display) {
        const auto current=display.markerLine();
        QPointer<ColorDisplaySettings> settings=&display;
        auto *menu=create(parent,"Marker Lines");
        if(!menu)return;
        auto *show=menu->addAction("Show Marker Lines");
        show->setCheckable(true);
        show->setChecked(current.visible);
        QObject::connect(show,&QAction::triggered,menu,[settings](bool value) {
            if(!settings)return;
            auto next=settings->markerLine();
            next.visible=value;
            settings->setMarkerLine(next);
        });
        choices(*menu,"Thickness",thicknessNames(),current.thickness-1,[settings](int i){
            if(!settings)return;
            auto next=settings->markerLine();
            next.thickness=i+1;
            settings->setMarkerLine(next);
        });
        choices(*menu,"Style",styleNames(),current.style,[settings](int i){
            if(!settings)return;
            auto next=settings->markerLine();
            next.style=MarkerLine::Style(i);
            settings->setMarkerLine(next);
        });
    }
    static void individual(QMenu &parent,MarkerPaintStore &store,const MarkerAnchor &anchor,const QString &native={}) {
        const auto *record=store.find(anchor,native);
        const auto stock=MarkerColorCommands::reference(native);
        if((!record && !stock) || !anchor.clip.isEmpty())return;
        auto *menu=create(parent,"Marker Line");
        if(!menu)return;
        const auto line=record?record->line:MarkerLineOverrides{};
        const auto edit=[&store,anchor,native,stock](auto change){
            const auto *current=store.find(anchor,native);
            if(!current && stock && store.assign(anchor,&*stock,native))current=store.find(anchor,native);
            if(!current)return;
            auto next=current->line;
            change(next);
            store.overrideLine(anchor,next);
        };
        choices(*menu,"Visibility",{"Use Global Setting","Always Show","Always Hide"},
                line.visible ? (*line.visible?1:2) : 0,[edit](int i){
            edit([i](auto &next){if(i)next.visible=i==1;else next.visible.reset();});
        });
        choices(*menu,"Thickness",QStringList{"Use Global Setting"}+thicknessNames(),
                line.thickness.value_or(0),[edit](int i){
            edit([i](auto &next){if(i)next.thickness=i;else next.thickness.reset();});
        });
        choices(*menu,"Style",QStringList{"Use Global Setting"}+styleNames(),
                line.style ? int(*line.style)+1 : 0,[edit](int i){
            edit([i](auto &next){if(i)next.style=MarkerLine::Style(i-1);else next.style.reset();});
        });
        menu->addSeparator();
        QObject::connect(menu->addAction("Reset to Global"),&QAction::triggered,menu,
                         [edit]{edit([](auto &next){next={};});});
    }
private:
    static QMenu *create(QMenu &parent,const QString &label) {
        for(auto *action:parent.actions())if(action->objectName()=="openGateMarkerLine")return nullptr;
        auto *menu=parent.addMenu(label);
        menu->setProperty("unboundOwnMenu",true);
        menu->menuAction()->setObjectName("openGateMarkerLine");
        QObject::connect(&parent,&QMenu::aboutToHide,menu,&QObject::deleteLater);
        return menu;
    }
    static QStringList thicknessNames(){return {"1 px","2 px","3 px","4 px","5 px","6 px"};}
    static QStringList styleNames(){return {"Solid","Dashed","Dotted"};}
    static void choices(QMenu &parent,const QString &label,const QStringList &items,int selected,
                        std::function<void(int)> set) {
        auto *menu=parent.addMenu(label);
        auto *group=new QActionGroup(menu);
        for(int i=0;i<items.size();++i) {
            auto *action=menu->addAction(items[i]);
            action->setCheckable(true);
            action->setChecked(i==selected);
            group->addAction(action);
            QObject::connect(action,&QAction::triggered,menu,[set,i]{set(i);});
        }
    }
};
}
