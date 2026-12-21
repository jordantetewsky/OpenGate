// SPDX-License-Identifier: MIT
#pragma once
#include <QLineEdit>
#include <QPainter>
#include <QToolButton>
#include <QResizeEvent>

namespace Unbound {
// The command search owns its clear control. Paint at logical pixel size so
// Resolve's QLineEdit action-icon styling cannot enlarge the cross.
class CommandSearchEdit : public QLineEdit {
    class ClearButton : public QToolButton {
    public:
        explicit ClearButton(QWidget *parent):QToolButton(parent){
            setObjectName("openGateCommandClearSearch");
            setAccessibleName(tr("Clear search"));setToolTip(tr("Clear search"));
            setFocusPolicy(Qt::NoFocus);setFixedSize(18,18);
        }
    protected:
        void paintEvent(QPaintEvent *) override {
            QPainter painter(this);painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(underMouse()?QColor(204,207,212):QColor(145,148,153),1.35,Qt::SolidLine,Qt::RoundCap));
            const QPointF center=QRectF(rect()).center();
            painter.drawLine(center-QPointF(3.5,3.5),center+QPointF(3.5,3.5));
            painter.drawLine(center+QPointF(-3.5,3.5),center+QPointF(3.5,-3.5));
        }
    };
public:
    explicit CommandSearchEdit(QWidget *parent):QLineEdit(parent),clearButton(new ClearButton(this)){
        setClearButtonEnabled(false);setTextMargins(0,0,22,0);
        clearButton->hide();
        connect(this,&QLineEdit::textChanged,clearButton,[this](const QString &text){clearButton->setVisible(!text.isEmpty());});
        connect(clearButton,&QToolButton::clicked,this,[this]{clear();setFocus(Qt::OtherFocusReason);});
    }
protected:
    void resizeEvent(QResizeEvent *event) override {
        QLineEdit::resizeEvent(event);
        clearButton->move(width()-clearButton->width()-4,(height()-clearButton->height())/2);
    }
private:
    ClearButton *clearButton;
};
}
