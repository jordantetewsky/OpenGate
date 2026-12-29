// SPDX-License-Identifier: MIT
#pragma once
#include "panelscalecontrols.h"
#include "timelineplayhead.h"
#include <QLabel>
#include <QTabBar>
#include <QUuid>
#include <optional>

namespace Unbound {
// A single accessory in the native tab row, owned by the managed viewport.
// The native tab remains responsible for the title, menu and drag surface.
class TimelinePaneControls : public QObject {
public:
    using Role=TimelinePlayhead::Role;
    explicit TimelinePaneControls(QWidget *viewport):QObject(viewport) {
        setObjectName("openGateTimelinePaneControls");
    }
    ~TimelinePaneControls() override {delete accessory.data();}
    static TimelinePaneControls *forView(QGraphicsView *view) {
        if(!view || !view->parentWidget())return nullptr;
        for(auto *child:view->parentWidget()->children())
            if(auto *controls=dynamic_cast<TimelinePaneControls *>(child))return controls;
        return nullptr;
    }
    std::function<double(const QString &)> value;
    std::function<void(const QString &,double)> set;
    std::function<void()> identityChanged;
    QString key() const {return identity;}
    void present(QTabBar *bar,QUuid project,QUuid sequence,std::optional<Role> role,bool stacked) {
        const auto next=project.isNull() || sequence.isNull()?QString():
            project.toString(QUuid::WithoutBraces)+"/"+sequence.toString(QUuid::WithoutBraces);
        if(next!=identity) {
            identity=next;
            if(identityChanged)identityChanged();
        }
        if(!stacked || !bar || identity.isEmpty()) {
            if(accessory)accessory->hide();
            return;
        }
        if(!accessory || strip!=bar)attach(bar);
        if(!accessory)return;
        const QString text=!role?QString():*role==Role::Program?"Program":*role==Role::Source?"Source":"Parked";
        if(label->text()!=text) {
            label->setText(text);
            label->setStyleSheet(text=="Program"?"color:#ff655d":text=="Source"?"color:#63b9ff":"color:#aaaeb5");
            label->setVisible(!text.isEmpty());
        }
        refresh();
        if(accessory->isHidden())accessory->show();
    }
    void refresh() {
        if(!button || !value)return;
        const auto text=QString::number(qRound(value(identity)*100))+"%";
        if(button->text()!=text)button->setText(text);
    }
private:
    QPointer<QWidget> accessory;
    QPointer<QTabBar> strip;
    QPointer<QLabel> label;
    QPointer<QToolButton> button;
    QString identity;
    void attach(QTabBar *bar) {
        delete accessory.data();
        // The scrolling viewport can sit between the strip and its row.
        for(auto *part=static_cast<QWidget *>(bar);part && part->parentWidget();part=part->parentWidget()) {
            auto *parent=part->parentWidget();
            auto *row=qobject_cast<QBoxLayout *>(parent->layout());
            if(row && row->direction()==QBoxLayout::LeftToRight && row->indexOf(part)>=0) {
                accessory=new QWidget(parent);
                accessory->setProperty("openGateChrome",true);
                accessory->setObjectName("openGateTimelinePaneAccessory");
                auto *tools=new QHBoxLayout(accessory);
                tools->setContentsMargins(3,0,3,0);
                tools->setSpacing(4);
                label=new QLabel(accessory);
                label->setAttribute(Qt::WA_TransparentForMouseEvents);
                tools->addWidget(label);
                button=new QToolButton(accessory);
                button->setObjectName("openGateTimelinePaneScale");
                button->setAutoRaise(true);
                button->setFocusPolicy(Qt::NoFocus);
                button->setPopupMode(QToolButton::InstantPopup);
                button->setToolTip("Content size for this timeline");
                button->setAccessibleName(button->toolTip());
                tools->addWidget(button);
                auto *menu=new QMenu(button);
                button->setMenu(menu);
                connect(menu,&QMenu::aboutToShow,this,[this,menu]{
                    menu->clear();
                    const auto target=identity;
                    if(target.isEmpty() || !value || !set)return;
                    menu->addSection("Timeline content size");
                    populatePanelScaleMenu(menu,menu,[this,target]{return value(target);},
                        [this,target](double factor){if(identity==target)set(target,factor);});
                });
                strip=bar;
                row->insertWidget(row->indexOf(part)+1,accessory);
                return;
            }
            if(parent->objectName()=="timelineTabsHolder" || parent->objectName()=="timelineViewsSplitter")break;
        }
    }
};
}
