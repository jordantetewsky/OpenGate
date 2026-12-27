// SPDX-License-Identifier: MIT
#pragma once
#include "colordisplaysettings.h"
#include "markerpaintstore.h"
#include "markerprevieworder.h"
#include "markercolorcommands.h"
#include "markeroptionsmenu.h"
#include <QActionGroup>
#include <QMenu>
#include <QSlider>
#include <QWidgetAction>
#include <QHBoxLayout>
#include <QLabel>

namespace Unbound {
// Both native menu entry points use the same independent inherited settings.
class MarkerLineMenu {
public:
    static void global(QMenu &parent,ColorDisplaySettings &display,MarkerPreviewOrder &preview) {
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
        sliderRow(*menu,"Thickness","openGateMarkerLineThickness",1,6,current.thickness," px",[settings](int i,bool live){
            if(!settings)return;
            auto next=settings->markerLine();
            next.thickness=i;
            if(live)settings->previewMarkerLine(next);
            else settings->setMarkerLine(next);
        });
        choices(*menu,"Style",styleNames(),current.style,[settings](int i){
            if(!settings)return;
            auto next=settings->markerLine();
            next.style=MarkerLine::Style(i);
            settings->setMarkerLine(next);
        });
        choices(*menu,"Layer",layers(),current.layer,[settings](int i){
            if(!settings)return;
            auto next=settings->markerLine();
            next.layer=MarkerLine::Layer(i);
            settings->setMarkerLine(next);
        });
        auto *tint=menu->addAction("Duration Tint");
        tint->setCheckable(true);
        tint->setChecked(current.tint);
        QObject::connect(tint,&QAction::triggered,menu,[settings](bool value){
            if(!settings)return;
            auto next=settings->markerLine();
            next.tint=value;
            settings->setMarkerLine(next);
        });
        opacity(*menu,current.opacity,[settings](int value,bool live){
            if(!settings)return;
            auto next=settings->markerLine();
            next.opacity=value;
            if(live)settings->previewMarkerLine(next);
            else settings->setMarkerLine(next);
        });
        const auto project=preview.project();
        choices(*menu,"Duration Preview",{"Name /// Notes","Notes /// Name"},preview.notesFirst(),
                [order=QPointer<MarkerPreviewOrder>(&preview),project](int i){
            if(order)order->set(project,i==1);
        });
        menu->actions().last()->setEnabled(!project.isNull());
        wheels(parent,display);
    }
    static void wheels(QMenu &parent,ColorDisplaySettings &display) {
        QPointer<ColorDisplaySettings> settings=&display;
        auto *marker=wheelMenu(parent,"Marker Wheel");
        auto *clip=wheelMenu(parent,"Clip Color Wheel");
        choices(*marker,"Appear at",{"Playhead","Cursor","Timeline Center"},display.markerLine().placement,[settings](int i){
            if(!settings)return;
            auto next=settings->markerLine();
            next.placement=MarkerLine::Placement(i);
            settings->setMarkerLine(next);
        });
        choices(*clip,"Appear at",{"Automatic","Playhead","Cursor","Timeline Center"},display.clipWheel()+1,
                [settings](int i){if(settings)settings->setClipWheel(i-1);});
        wheelInput(*marker,settings,true);
        wheelInput(*clip,settings,false);
        auto *dialog=marker->addAction("Open marker dialog after selection");
        dialog->setCheckable(true);
        dialog->setChecked(display.openMarkerDialog());
        QObject::connect(dialog,&QAction::triggered,marker,[settings](bool enabled){
            if(settings)settings->setOpenMarkerDialog(enabled);
        });
    }
    static void individual(QMenu &parent,MarkerPaintStore &store,const MarkerAnchor &anchor,
                           const QString &native={},bool duration=false) {
        const auto *record=store.find(anchor,native);
        const auto stock=MarkerColorCommands::reference(native).value_or(MarkerColorCommands::unknown());
        if(!anchor.clip.isEmpty())return;
        auto *menu=create(parent,"Marker Line");
        if(!menu)return;
        const auto line=record?record->line:MarkerLineOverrides{};
        const auto edit=[&store,anchor,native,stock](auto change){
            const auto *current=store.find(anchor,native);
            if(!current && store.assign(anchor,&stock,native.isEmpty()?"Unknown":native))current=store.find(anchor,native);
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
        choices(*menu,"Layer",QStringList{"Use Global Setting"}+layers(),
                line.layer?int(*line.layer)+1:0,[edit](int i){
            edit([i](auto &next){if(i)next.layer=MarkerLine::Layer(i-1);else next.layer.reset();});
        });
        if(duration) {
            choices(*menu,"Duration Tint",{"Use Global Setting","Always Show","Always Hide"},
                    line.tint?(*line.tint?1:2):0,[edit](int i){
                edit([i](auto &next){if(i)next.tint=i==1;else next.tint.reset();});
            });
            auto *display=ColorDisplaySettings::shared();
            opacity(*menu,line.resolve(display?display->markerLine():MarkerLine{}).opacity,
                    [edit,&store,anchor](int value,bool live){
                if(live) {
                    store.previewOpacity(anchor,value);
                    return;
                }
                store.previewOpacity(anchor,{});
                edit([value](auto &next){next.opacity=value;});
            });
            QObject::connect(menu->addAction("Use Global Tint Opacity"),&QAction::triggered,menu,
                             [edit]{edit([](auto &next){next.opacity.reset();});});
        }
        menu->addSeparator();
        QObject::connect(menu->addAction("Reset to Global"),&QAction::triggered,menu,
                         [edit]{edit([](auto &next){next={};});});
    }
private:
    static void wheelInput(QMenu &menu,QPointer<ColorDisplaySettings> settings,bool marker) {
        const auto input=settings->wheelInput(marker);
        choices(menu,"Mouse Scroll Direction",{"Normal","Reversed"},input.reversed,[settings,marker](int index){
            if(!settings)return;
            auto next=settings->wheelInput(marker);
            next.reversed=index==1;
            settings->setWheelInput(marker,next);
        });
        auto *flick=menu.addAction("Flick");
        flick->setCheckable(true);
        flick->setChecked(input.flick);
        QObject::connect(flick,&QAction::triggered,&menu,[settings,marker](bool enabled){
            if(!settings)return;
            auto next=settings->wheelInput(marker);
            next.flick=enabled;
            settings->setWheelInput(marker,next);
        });
    }
    static QMenu *wheelMenu(QMenu &parent,const QString &name) {
        auto *wheel=MarkerOptionsMenu::add(parent,name);
        QObject::connect(&parent,&QMenu::aboutToHide,wheel,&QObject::deleteLater);
        return wheel;
    }
    static QMenu *create(QMenu &parent,const QString &label) {
        for(auto *action:parent.actions())if(action->objectName()=="openGateMarkerLine")return nullptr;
        auto *menu=MarkerOptionsMenu::add(parent,label);
        menu->menuAction()->setObjectName("openGateMarkerLine");
        QObject::connect(&parent,&QMenu::aboutToHide,menu,&QObject::deleteLater);
        return menu;
    }
    static QStringList thicknessNames(){return {"1 px","2 px","3 px","4 px","5 px","6 px"};}
    static QStringList styleNames(){return {"Solid","Dashed","Dotted"};}
    static QStringList layers(){return {"Behind Clips","Above Clips","Above Playhead"};}
    using SliderChange=std::function<void(int,bool)>;
    static void opacity(QMenu &menu,int value,SliderChange set) {
        sliderRow(menu,"Tint Opacity","openGateDurationTintOpacity",0,100,value,"%",std::move(set));
    }
    static void sliderRow(QMenu &menu,const QString &name,const QString &id,int minimum,int maximum,
                          int value,const QString &suffix,SliderChange set) {
        auto *action=new QWidgetAction(&menu);
        auto *row=new QWidget;
        auto *layout=new QHBoxLayout(row);
        auto *slider=new QSlider(Qt::Horizontal,row);
        slider->setObjectName(id);
        slider->setAccessibleName(name);
        slider->setRange(minimum,maximum);
        slider->setValue(value);
        auto *label=new QLabel(QString::number(value)+suffix,row);
        layout->addWidget(new QLabel(name,row));
        layout->addWidget(slider);
        layout->addWidget(label);
        action->setDefaultWidget(row);
        menu.addAction(action);
        QObject::connect(slider,&QSlider::valueChanged,row,[slider,label,set,suffix](int next){
            label->setText(QString::number(next)+suffix);
            set(next,slider->isSliderDown());
        });
        QObject::connect(slider,&QSlider::sliderReleased,row,[slider,set]{set(slider->value(),false);});
        QObject::connect(&menu,&QMenu::aboutToHide,row,[slider]{slider->setSliderDown(false);});
    }
    static void choices(QMenu &parent,const QString &label,const QStringList &items,int selected,
                        std::function<void(int)> set) {
        auto *menu=MarkerOptionsMenu::add(parent,label);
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
