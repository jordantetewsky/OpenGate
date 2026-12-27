// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxfields.h"
#include <QFrame>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QStyle>
#include <QStyleOptionSizeGrip>
#include <QPainter>
#include <QTextEdit>
#include <QToolButton>
#include <functional>

namespace Unbound {
// A standard QSizeGrip resizes the enclosing window. A pinned box must
// resize only itself, even when nested in a managed timeline.
class MarkerBoxGrip : public QWidget {
public:
    explicit MarkerBoxGrip(QWidget *parent):QWidget(parent) {
        setCursor(Qt::SizeFDiagCursor);
        setFixedSize(14,14);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        QStyleOptionSizeGrip option;
        option.initFrom(this);
        option.corner=Qt::BottomRightCorner;
        style()->drawControl(QStyle::CE_SizeGrip,&option,&painter,this);
    }
    void mousePressEvent(QMouseEvent *event) override {
        origin=event->globalPos();
        size=parentWidget()->size();
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if(!(event->buttons()&Qt::LeftButton))return;
        const auto change=event->globalPos()-origin;
        parentWidget()->resize(size+QSize(change.x(),change.y()));
    }
private:
    QPoint origin;
    QSize size;
};
class MarkerBox : public QFrame {
public:
    enum class Placement {Pinned,Floating,Docked};
    std::function<void(Placement)> place;
    std::function<void(QPoint)> dropped;
    std::function<void()> dismissed;
    std::function<void(QString,bool)> selectField;
    explicit MarkerBox(QWidget *parent,MarkerBoxFields &fields):QFrame(parent),fields(fields) {
        setObjectName("openGateMarkerBox");
        setMinimumSize(156,76);
        resize(330,148);
        setFrameShape(QFrame::StyledPanel);
        setAutoFillBackground(true);
        setFocusPolicy(Qt::NoFocus);
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(5,3,5,3);
        layout->setSpacing(2);
        auto *bar=new QHBoxLayout;
        bar->setSpacing(2);
        layout->addLayout(bar);
        title=new QLabel(this);
        title->setObjectName("openGateMarkerBoxHandle");
        title->setMinimumWidth(12);
        title->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        title->setCursor(Qt::OpenHandCursor);
        title->installEventFilter(this);
        bar->addWidget(title,1);
        pin=button(*bar,"Pin to Timecode","⌖");
        pin->setCheckable(true);
        connect(pin,&QToolButton::clicked,this,[this](bool checked){
            place(checked?Placement::Pinned:Placement::Floating);
        });
        auto *dock=button(*bar,"Dock at timeline edge","▣");
        connect(dock,&QToolButton::clicked,this,[this]{
            place(mode==Placement::Docked?Placement::Floating:Placement::Docked);
        });
        auto *settings=button(*bar,"Marker fields","⋯");
        auto *menu=new QMenu(settings);
        menu->setProperty("unboundOwnMenu",true);
        settings->setMenu(menu);
        settings->setPopupMode(QToolButton::InstantPopup);
        connect(menu,&QMenu::aboutToShow,this,[this,menu]{
            menu->clear();
            for(const auto &name:content.fields()) {
                auto *choice=menu->addAction(name);
                choice->setCheckable(true);
                choice->setChecked(this->fields.includes(name));
                connect(choice,&QAction::triggered,this,[this,name](bool on){selectField(name,on);});
            }
        });
        auto *close=button(*bar,"Close Marker Box","×");
        connect(close,&QToolButton::clicked,this,[this]{dismissed();});
        body=new QTextEdit(this);
        body->setObjectName("openGateMarkerBoxText");
        body->setReadOnly(true);
        body->setFocusPolicy(Qt::NoFocus);
        body->setAcceptRichText(false);
        body->setFrameShape(QFrame::NoFrame);
        body->setLineWrapMode(QTextEdit::WidgetWidth);
        body->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        body->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        body->setMinimumSize(0,0);
        layout->addWidget(body,1);
        auto *grip=new MarkerBoxGrip(this);
        grip->setObjectName("openGateMarkerBoxSize");
        layout->addWidget(grip,0,Qt::AlignRight);
    }
    void showContent(const MarkerBoxContent &next,const QColor &accent) {
        if(color==accent && content.text==next.text && content.columns==next.columns)return;
        content=next;
        const auto text=content.display(fields);
        if(body->toPlainText()!=text)body->setPlainText(text);
        if(color!=accent) {
            color=accent;
            setStyleSheet("QFrame#openGateMarkerBox { background:#1b1c21; border-left:3px solid "+
                          accent.name()+"; } QTextEdit {background:#1b1c21; color:#f2f2f3;}");
        }
        const auto label=content.text.name.isEmpty()?QString("Marker"):content.text.name;
        if(title->text()!=label)title->setText(label);
        setWindowTitle(label);
    }
    void refreshFields(){body->setPlainText(content.display(fields));}
    void attach(QWidget *surface,Placement next) {
        const auto size=this->size();
        const auto global=mapToGlobal({});
        const auto flags=next==Placement::Floating?Qt::WindowFlags(Qt::Tool):Qt::WindowFlags(Qt::Widget);
        auto *parent=next==Placement::Floating?surface->window():surface;
        if(parentWidget()!=parent || isWindow()!=(next==Placement::Floating)) {
            setParent(parent,flags);
            resize(size);
            move(next==Placement::Floating?global:parent->mapFromGlobal(global));
        }
        mode=next;
        pin->setChecked(next==Placement::Pinned);
    }
    bool moving() const {return dragging;}
protected:
    void closeEvent(QCloseEvent *event) override {
        event->accept();
        if(dismissed)dismissed();
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object!=title)return false;
        const auto type=event->type();
        if(type!=QEvent::MouseButtonPress && type!=QEvent::MouseMove && type!=QEvent::MouseButtonRelease)return false;
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(type==QEvent::MouseButtonPress && mouse->button()==Qt::LeftButton) {
            dragging=true;
            offset=mouse->globalPos()-mapToGlobal({});
            raise();
            return true;
        }
        if(!dragging)return false;
        const auto global=mouse->globalPos()-offset;
        move(isWindow()?global:parentWidget()->mapFromGlobal(global));
        if(type==QEvent::MouseButtonRelease) {
            dragging=false;
            dropped(global);
        }
        return true;
    }
private:
    MarkerBoxFields &fields;
    MarkerBoxContent content;
    QColor color;
    QLabel *title=nullptr;
    QTextEdit *body=nullptr;
    QToolButton *pin=nullptr;
    Placement mode=Placement::Pinned;
    QPoint offset;
    bool dragging=false;
    QToolButton *button(QHBoxLayout &bar,const QString &name,const QString &symbol) {
        auto *result=new QToolButton(this);
        result->setAutoRaise(true);
        result->setFixedSize(23,23);
        result->setAccessibleName(name);
        result->setToolTip(name);
        result->setText(symbol);
        result->setFocusPolicy(Qt::NoFocus);
        bar.addWidget(result);
        return result;
    }
};
}
