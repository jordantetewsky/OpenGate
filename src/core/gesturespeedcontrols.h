// SPDX-License-Identifier: MIT
#pragma once
#include "gesturespeed.h"
#include <QAbstractButton>
#include <QButtonGroup>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>

namespace Unbound {
class GestureSpeedControls : public QWidget {
public:
    explicit GestureSpeedControls(QWidget *parent):QWidget(parent) {
        auto *grid=new QGridLayout(this);
        grid->setContentsMargins(0,0,0,0);
        grid->setSpacing(4);
        for(int row=0;row<2;++row) {
            const auto action=row?GestureSpeed::Action::Drag:GestureSpeed::Action::Jog;
            const auto title=row?tr("Clip Drag"):tr("Jog / Scrub");
            labels[row]=new QLabel(title,this);
            labels[row]->setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Preferred);
            grid->addWidget(labels[row],row,0);
            auto *group=new QButtonGroup(this);
            for(int column=0;column<3;++column) {
                const auto mode=GestureSpeed::Mode(column);
                auto *key=new Key(this);
                key->setText(GestureSpeed::label(mode));
                key->setObjectName("openGateSpeed"+QString(row?"Drag":"Jog")+key->text());
                key->setAccessibleName(title+" "+key->text());
                key->setToolTip(tr("%1 · %2×").arg(title).arg(mode==GestureSpeed::Mode::Fine?.25:
                    mode==GestureSpeed::Mode::Normal?1.:row?1.5:2.));
                group->addButton(key,column);
                keys[row][column]=key;
                grid->addWidget(key,row,column+1);
                connect(key,&QAbstractButton::clicked,this,[action,mode]{GestureSpeed::session().select(action,mode);});
            }
        }
        GestureSpeed::session().observe(this,[this]{sync();});
        sync();
    }
    void highlight(GestureSpeed::Action action) {
        if(active==action)return;
        active=action;
        for(int row=0;row<2;++row)
            labels[row]->setStyleSheet(int(action)==row+1?"color:#eeeeee":"color:#96989b");
    }
    // The Speed Editor uses the same button artwork with independent rates.
    class Key : public QAbstractButton {
    public:
        explicit Key(QWidget *parent):QAbstractButton(parent) {
            setCheckable(true);
            setFocusPolicy(Qt::NoFocus);
            setCursor(Qt::PointingHandCursor);
            setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        }
        QSize sizeHint() const override {return {fontMetrics().horizontalAdvance(text())+10,30};}
        QSize minimumSizeHint() const override {return {0,30};}
    protected:
        void paintEvent(QPaintEvent *) override {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const auto face=rect().adjusted(1,1,-2,-2);
            QLinearGradient fill(face.topLeft(),face.bottomLeft());
            fill.setColorAt(0,underMouse()?QColor("#464b50"):QColor("#383c40"));
            fill.setColorAt(1,isDown()?QColor("#17191c"):QColor("#282b2e"));
            p.setPen(QColor("#101113"));
            p.setBrush(fill);
            p.drawRoundedRect(face,2,2);
            p.fillRect(width()/2-5,5,10,2,isChecked()?QColor("#ff3441"):QColor("#17191b"));
            p.setPen(isChecked()?QColor("#f4f4f4"):QColor("#c1c4c6"));
            p.drawText(face.adjusted(0,6,0,0),Qt::AlignCenter,fontMetrics().elidedText(text(),Qt::ElideRight,face.width()-4));
        }
    };
private:
    QLabel *labels[2]{};
    Key *keys[2][3]{};
    GestureSpeed::Action active=GestureSpeed::Action::None;
    void sync() {
        for(int row=0;row<2;++row)keys[row][int(GestureSpeed::session().mode(row?GestureSpeed::Action::Drag:GestureSpeed::Action::Jog))]->setChecked(true);
    }
};
}
