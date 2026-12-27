// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxfields.h"
#include "markerboxcontrol.h"
#include "markerboxeditor.h"
#include "colorpresetpaint.h"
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
    enum class Placement {Pinned,Unpinned,Floating,Docked};
    std::function<void(Placement)> place;
    std::function<void(QPoint)> dropped;
    std::function<void()> dismissed;
    std::function<void()> edit;
    std::function<void(const MarkerText &,const MarkerText &)> commit;
    std::function<void()> resized;
    bool behindClips=false;
    std::function<void(QString,bool)> selectField;
    explicit MarkerBox(QWidget *parent,MarkerBoxFields &fields):QFrame(parent),fields(fields) {
        setObjectName("openGateMarkerBox");
        setMinimumSize(156,76);
        resize(330,126);
        setFrameShape(QFrame::NoFrame);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setFocusPolicy(Qt::NoFocus);
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(10,5,7,4);
        layout->setSpacing(0);
        auto *bar=new QHBoxLayout;
        bar->setSpacing(1);
        layout->addLayout(bar);
        title=new QLabel(this);
        title->setObjectName("openGateMarkerBoxHandle");
        title->setTextFormat(Qt::PlainText);
        title->setStyleSheet("color:#e4e5e8; background:transparent;");
        title->setMinimumWidth(12);
        title->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        title->setCursor(Qt::OpenHandCursor);
        title->installEventFilter(this);
        auto *close=new MarkerBoxControl(this,MarkerBoxControl::Close,"Close Marker Box");
        pin=new MarkerBoxControl(this,MarkerBoxControl::Timecode,"Pin to Timecode");
        above=new MarkerBoxControl(this,MarkerBoxControl::KeepAbove,"Keep on Top");
        bar->addWidget(close);
        bar->addWidget(pin);
        bar->addWidget(above);
        bar->addWidget(title,1);
        connect(close,&QToolButton::clicked,this,[this]{dismissed();});
        connect(pin,&QToolButton::clicked,this,[this](bool checked){
            place(checked?Placement::Pinned:Placement::Unpinned);
        });
        connect(above,&QToolButton::clicked,this,[this](bool checked){
            if(checked)raise();
            if(mode==Placement::Floating) {
                setWindowFlag(Qt::WindowStaysOnTopHint,checked);
                show();
            }
        });
        auto *menu=new QMenu(this);
        menu->setProperty("unboundOwnMenu",true);
        setContextMenuPolicy(Qt::CustomContextMenu);
        connect(this,&QWidget::customContextMenuRequested,this,[this,menu](QPoint at){menu->popup(mapToGlobal(at));});
        connect(menu,&QMenu::aboutToShow,this,[this,menu]{
            menu->clear();
            connect(menu->addAction("Edit Marker"),&QAction::triggered,this,[this]{if(edit)edit();});
            connect(menu->addAction("Dock at Timeline Edge"),&QAction::triggered,this,[this]{place(Placement::Docked);});
            connect(menu->addAction("Float"),&QAction::triggered,this,[this]{place(Placement::Floating);});
            auto *behind=menu->addAction("Behind Clips");
            behind->setCheckable(true);
            behind->setChecked(behindClips);
            connect(behind,&QAction::triggered,this,[this](bool enabled){
                behindClips=enabled;
                if(resized)resized();
            });
            menu->addSeparator();
            for(const auto &name:content.fields()) {
                auto *choice=menu->addAction(name);
                choice->setCheckable(true);
                choice->setChecked(this->fields.includes(name));
                connect(choice,&QAction::triggered,this,[this,name](bool on){selectField(name,on);});
            }
        });
        body=new QTextEdit(this);
        body->setObjectName("openGateMarkerBoxText");
        body->setReadOnly(true);
        body->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(body,&QWidget::customContextMenuRequested,this,[this,menu](QPoint at){
            menu->popup(body->viewport()->mapToGlobal(at));
        });
        body->viewport()->installEventFilter(this);
        body->viewport()->setCursor(Qt::OpenHandCursor);
        body->setStyleSheet("QTextEdit { background:transparent; color:#f5f5f6; border:0; }");
        body->viewport()->setAutoFillBackground(false);
        body->setFocusPolicy(Qt::NoFocus);
        body->setAcceptRichText(false);
        body->setFrameShape(QFrame::NoFrame);
        body->setLineWrapMode(QTextEdit::WidgetWidth);
        body->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        body->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        body->setMinimumSize(0,0);
        layout->addWidget(body,1);
        editor=new MarkerBoxEditor(this);
        editor->done=[this]{body->show();refreshFields();};
        editor->commit=[this](const MarkerText &before,const MarkerText &next){commit(before,next);};
        layout->addWidget(editor,1);
        auto *grip=new MarkerBoxGrip(this);
        grip->setObjectName("openGateMarkerBoxSize");
        layout->addWidget(grip,0,Qt::AlignRight);
    }
    void showContent(const MarkerBoxContent &next,const QColor &accent) {
        if(color==accent && content.text==next.text && content.columns==next.columns)return;
        content=next;
        refreshFields();
        if(color!=accent) {
            color=accent;
            update();
        }
        const auto label=content.text.name.isEmpty()?QString("Marker"):content.text.name;
        setWindowTitle(label);
    }
    void refreshFields(){
        const auto text=content.display(fields);
        if(body->toPlainText()!=text)body->setPlainText(text);
        const auto time=content.timeRow(fields);
        if(title->text()!=time)title->setText(time);
        title->setToolTip(time);
    }
    void setPaint(const ColorPreset &paint) {
        if(swatch && *swatch==paint)return;
        swatch=paint;
        update();
    }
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
        if(next==Placement::Floating && above->isChecked())setWindowFlag(Qt::WindowStaysOnTopHint,true);
    }
    bool moving() const {return dragging;}
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(),QColor("#1f2025"));
        const auto brush=swatch?ColorPresetPaint{}.brush(*swatch,rect()):QBrush(color);
        painter.setOpacity(.14);
        painter.fillRect(rect(),brush);
        painter.setOpacity(1.);
        painter.fillRect(QRect(0,0,2,height()),brush);
        painter.fillRect(QRect(0,0,width(),2),brush);
    }
    void resizeEvent(QResizeEvent *event) override {
        QFrame::resizeEvent(event);
        if(resized)resized();
    }
    void closeEvent(QCloseEvent *event) override {
        event->accept();
        if(dismissed)dismissed();
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object!=title && (!body || object!=body->viewport()))return false;
        const auto type=event->type();
        if(type==QEvent::MouseButtonDblClick && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) {
            dragging=false;
            if(object==body->viewport() && commit) {
                const bool notes=body->cursorForPosition(static_cast<QMouseEvent *>(event)->pos()).blockNumber()>0;
                body->hide();
                editor->start(content.text,notes);
            } else if(edit)edit();
            return true;
        }
        if(type!=QEvent::MouseButtonPress && type!=QEvent::MouseMove && type!=QEvent::MouseButtonRelease)return false;
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(type==QEvent::MouseButtonPress && mouse->button()==Qt::LeftButton) {
            dragging=true;
            clearMask();
            offset=mouse->globalPos()-mapToGlobal({});
            raise();
            return true;
        }
        if(!dragging)return false;
        const auto global=mouse->globalPos()-offset;
        moveTo(isWindow()?global:parentWidget()->mapFromGlobal(global));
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
    std::optional<ColorPreset> swatch;
    QLabel *title=nullptr;
    QTextEdit *body=nullptr;
    MarkerBoxEditor *editor=nullptr;
    QToolButton *pin=nullptr;
    QToolButton *above=nullptr;
    Placement mode=Placement::Pinned;
    QPoint offset;
    bool dragging=false;
public:
    void moveTo(QPoint next) {
        if(pos()==next)return;
        const auto old=geometry();
        move(next);
        if(!isWindow() && parentWidget())parentWidget()->update(QRegion(old).subtracted(geometry()));
        update();
        body->viewport()->update();
    }
};
}
