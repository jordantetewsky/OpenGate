// SPDX-License-Identifier: MIT
#pragma once
#include "timelinestacklayout.h"
#include <QActionGroup>
#include <QMenu>
#include <optional>

namespace Unbound {
// Keep the shared layout commands in Timeline View Options. The flat Panels
// menu also offers recovery when the toolbar is out of reach.
class TimelineLayoutMenu : public QObject {
public:
    explicit TimelineLayoutMenu(TimelineStackLayout &layout):layout(layout) {}
    std::function<void()> changed;
    void prepare(QMenu &menu) {
        auto *owner=layout.owner();
        if(!owner || !owner->isVisible())return;
        auto *add=owner->findChild<QAbstractButton *>("btnAddNewTimelineView");
        auto *choice=menu.findChild<QMenu *>("openGateTimelineArrangement",Qt::FindDirectChildrenOnly);
        if(!choice) {
            choice=menu.addMenu("Timeline Layout");
            choice->setObjectName("openGateTimelineArrangement");
            choice->setProperty("unboundOwnMenu",true);
            auto *group=new QActionGroup(choice);
            for(const auto orientation:{Qt::Vertical,Qt::Horizontal}) {
                auto *action=choice->addAction(orientation==Qt::Vertical?"Stacked":"Side by Side");
                action->setCheckable(true);
                group->addAction(action);
                connect(action,&QAction::triggered,this,[this,orientation]{
                    auto *splitter=layout.owner();
                    if(!splitter || !splitter->isVisible())return;
                    if(splitter->count()>1) {
                        layout.orient(orientation);
                        return;
                    }
                    auto *button=splitter->findChild<QAbstractButton *>("btnAddNewTimelineView");
                    if(!button || !button->isVisible() || !button->isEnabled())return;
                    requested=orientation;
                    button->click();
                    if(changed)changed();
                });
            }
        }
        prepareReturn(*choice);
        choice->menuAction()->setEnabled(layout.hasFloats() || owner->count()>1 ||
                                         (add && add->isVisible() && add->isEnabled()));
        choice->actions()[0]->setChecked(owner->count()>1 && owner->orientation()==Qt::Vertical);
        choice->actions()[1]->setChecked(owner->count()>1 && owner->orientation()==Qt::Horizontal);
    }
    void preparePanels(QMenu &menu) {
        const auto name=menu.objectName()=="openGateShowPanel"?
            "openGateShowPanel_frameConformTimelines":"openGatePanelToggle_frameConformTimelines";
        auto *timeline=menu.findChild<QAction *>(name,Qt::FindDirectChildrenOnly);
        if(timeline && timeline->isVisible())prepareReturn(menu,timeline);
    }
    bool waiting() const {return requested.has_value();}
    void settle(bool reset) {
        if(reset)requested.reset();
        if(!requested || !layout.owner() || layout.owner()->count()<2)return;
        layout.orient(*requested);
        requested.reset();
    }
private:
    TimelineStackLayout &layout;
    std::optional<Qt::Orientation> requested;
    void prepareReturn(QMenu &menu,QAction *after=nullptr) {
        auto *action=menu.findChild<QAction *>("openGateReturnTimelines",Qt::FindDirectChildrenOnly);
        const bool available=layout.owner() && layout.owner()->isVisible() && layout.hasFloats();
        if(!action && !available)return;
        if(!action) {
            action=new QAction("Return All Timelines to Main View",&menu);
            action->setObjectName("openGateReturnTimelines");
            const auto rows=menu.actions();
            const auto next=after?rows.indexOf(after)+1:rows.size();
            menu.insertAction(rows.value(next),action);
            connect(action,&QAction::triggered,this,[this]{
                if(layout.owner() && layout.owner()->isVisible())layout.dockAll();
            });
        }
        action->setEnabled(available);
        action->setVisible(!after || available);
    }
};
}
