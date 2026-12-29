// SPDX-License-Identifier: MIT
#pragma once
#include <QFrame>
#include <QHBoxLayout>
#include <QMenu>
#include <QResizeEvent>
#include <QToolButton>
#include <functional>
#include <array>

namespace Unbound {
// Compact profile entry points shared by native, grouped and floating headers.
class TimelineProfileStrip : public QWidget {
public:
    struct Source {
        QString label;
        std::function<QString()> active;
        std::function<QList<QPair<QString,QString>>()> choices;
        std::function<void(QString)> select;
    };
    explicit TimelineProfileStrip(QWidget *parent,std::array<Source,3> sources):QWidget(parent),sources(std::move(sources)) {
        setObjectName("openGateTimelineProfiles");setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        auto *row=new QHBoxLayout(this);row->setContentsMargins(0,0,0,0);row->setSpacing(3);
        for(int i=0;i<3;++i){
            dividers[i]=divider();row->addWidget(dividers[i]);
            buttons[i]=button();buttons[i]->setObjectName("openGateTimelineProfile"+QString::number(i));row->addWidget(buttons[i]);
            auto *menu=new QMenu(buttons[i]);buttons[i]->setMenu(menu);
            connect(menu,&QMenu::aboutToShow,this,[this,menu,i]{populate(menu,i);});
        }
        overflow=button();overflow->setText("Profiles");auto *menu=new QMenu(overflow);overflow->setMenu(menu);row->addWidget(overflow);
        connect(menu,&QMenu::aboutToShow,this,[this,menu]{menu->clear();for(int i=0;i<3;++i)populate(menu->addMenu(this->sources[i].label),i);});
        row->addWidget(divider());row->addStretch(1);
        refreshProfiles();
    }
    void refreshProfiles(){
        for(int i=0;i<3;++i)titles[i]=sources[i].label+": "+(sources[i].active?sources[i].active():QString());
        refresh();
    }
    QSize minimumSizeHint() const override{return {92,22};}
    QSize sizeHint() const override{return {610,22};}
protected:
    void resizeEvent(QResizeEvent *event) override{QWidget::resizeEvent(event);refresh();}
private:
    std::array<Source,3> sources;
    std::array<QString,3> titles;
    std::array<QToolButton *,3> buttons{};std::array<QFrame *,3> dividers{};
    QToolButton *overflow=nullptr;
    QFrame *divider(){auto *line=new QFrame(this);line->setFrameShape(QFrame::VLine);line->setFixedWidth(1);line->setFixedHeight(16);return line;}
    QToolButton *button(){auto *b=new QToolButton(this);b->setAutoRaise(true);b->setFocusPolicy(Qt::NoFocus);b->setPopupMode(QToolButton::InstantPopup);b->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);return b;}
    void refresh(){
        const bool compact=width()<350;
        overflow->setVisible(compact);
        if (compact) overflow->setMaximumWidth(qMax(0,width()-12));
        for(int i=0;i<3;++i){
            auto *b=buttons[i];b->setVisible(!compact);dividers[i]->setVisible(!compact || i==0);
            const auto &title=titles[i];
            const auto abbreviated=b->fontMetrics().elidedText(title,Qt::ElideRight,qMax(30,(width()-28)/3-18));
            if(b->text()!=abbreviated)b->setText(abbreviated);
            if(b->toolTip()!=title)b->setToolTip(title);
        }
    }
    void populate(QMenu *menu,int index){
        menu->clear();auto &source=sources[index];const auto active=source.active?source.active():QString();
        for(const auto &choice:source.choices()){
            auto *action=menu->addAction(choice.second);action->setCheckable(true);action->setChecked(choice.second==active);
            connect(action,&QAction::triggered,this,[this,index,id=choice.first]{sources[index].select(id);refreshProfiles();});
        }
    }
};
}
