// SPDX-License-Identifier: MIT
#pragma once
#include "gesturespeedcontrols.h"
#include "speededitormonitorfeed.h"
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

namespace Unbound {
// Both presentations edit the same live wheel settings. The short row follows
// the held operation and the expanded pane shows all saved rates.
class SpeedEditorPrecisionControls : public QWidget {
public:
    using Operation=SpeedEditorPrecision::Operation;
    using Mode=GestureSpeed::Mode;
    explicit SpeedEditorPrecisionControls(QWidget *parent):QWidget(parent) {
        auto *layout=new QHBoxLayout(this);
        layout->setContentsMargins(0,0,0,0);
        layout->setSpacing(4);
        active=new Row(this,"Active");
        layout->addWidget(active,1);
        toggle=new QToolButton(this);
        toggle->setObjectName("openGateWheelPrecisionToggle");
        toggle->setText(tr("Precision"));
        toggle->setCheckable(true);
        toggle->setFocusPolicy(Qt::NoFocus);
        toggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        toggle->setToolTip(tr("Show all Speed Editor precision settings"));
        layout->addWidget(toggle);
        connect(toggle,&QToolButton::clicked,this,[this](bool expanded){
            if(model)model->expand(expanded);
            sync();
        });
    }
    QWidget *makePane(QWidget *parent) {
        pane=new QScrollArea(parent);
        pane->setObjectName("openGateWheelPrecisionPane");
        pane->setFrameShape(QFrame::NoFrame);
        pane->setWidgetResizable(true);
        pane->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Ignored);
        auto *body=new QWidget(pane);
        auto *layout=new QVBoxLayout(body);
        layout->setContentsMargins(4,0,4,0);
        layout->setSpacing(6);
        for(int i=0;i<SpeedEditorPrecision::count;++i) {
            rows[i]=new Row(body,SpeedEditorPrecision::id(Operation(i)),true);
            layout->addWidget(rows[i]);
        }
        layout->addStretch();
        pane->setWidget(body);
        pane->hide();
        return pane;
    }
    void refresh() {
        model=SpeedEditorMonitorFeed::precision();
        if(model)model->observe(this,[this]{if(isVisible())sync();});
        sync();
    }
private:
    class Row : public QWidget {
    public:
        Row(QWidget *parent,QString id,bool stacked=false):QWidget(parent) {
            auto *layout=new QBoxLayout(stacked?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight,this);
            layout->setContentsMargins(0,0,0,0);
            layout->setSpacing(4);
            title=new QLabel(this);
            title->setObjectName("openGateWheelLabel"+id);
            layout->addWidget(title);
            auto *buttons=new QHBoxLayout;
            buttons->setSpacing(4);
            auto *group=new QButtonGroup(this);
            for(int i=0;i<3;++i) {
                auto *key=new GestureSpeedControls::Key(this);
                key->setText(GestureSpeed::label(Mode(i)));
                key->setObjectName("openGateWheel"+id+key->text());
                group->addButton(key,i);
                buttons->addWidget(key);
                keys[i]=key;
                connect(key,&QAbstractButton::clicked,this,[this,i]{
                    if(model && !model->select(operation,Mode(i)))display(model,operation);
                });
            }
            layout->addLayout(buttons,1);
        }
        void display(SpeedEditorPrecision *settings,Operation target) {
            operation=target;
            model=settings;
            const auto name=SpeedEditorPrecision::label(target);
            title->setText(name);
            title->setStyleSheet(target==model->current()?"color:#eeeeee":"color:#96989b");
            for(int i=0;i<3;++i) {
                keys[i]->setVisible(target!=Operation::Vertical);
                keys[i]->setChecked(model->mode(target)==Mode(i));
                keys[i]->setAccessibleName(name+" "+keys[i]->text());
            }
        }
    private:
        QPointer<SpeedEditorPrecision> model;
        Operation operation=Operation::Jog;
        QLabel *title;
        GestureSpeedControls::Key *keys[3]{};
    };
    QPointer<SpeedEditorPrecision> model;
    QScrollArea *pane=nullptr;
    Row *active;
    QToolButton *toggle;
    Row *rows[SpeedEditorPrecision::count]{};
    void sync() {
        setVisible(bool(model));
        if(!model){pane->hide();return;}
        active->display(model,model->current());
        toggle->setChecked(model->isExpanded());
        toggle->setArrowType(model->isExpanded()?Qt::LeftArrow:Qt::RightArrow);
        pane->setVisible(model->isExpanded());
        if(model->isExpanded())for(int i=0;i<SpeedEditorPrecision::count;++i)rows[i]->display(model,Operation(i));
    }
};
}
