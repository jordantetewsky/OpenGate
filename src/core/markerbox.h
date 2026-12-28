// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxfields.h"
#include "markerboxcontrol.h"
#include "markerboxeditor.h"
#include "colorpresetpaint.h"
#include <QFrame>
#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QTextEdit>
#include <QToolButton>
#include <functional>
#include <utility>
#include <QtMath>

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
        painter.setPen(QColor(230,232,236,130));
        for(int inset:{4,8,12})painter.drawLine(13-inset,13,13,13-inset);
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
    std::function<void()> engaged;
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
        setAttribute(Qt::WA_NoMousePropagation);
        installEventFilter(this);
        setFocusPolicy(Qt::NoFocus);
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(8,5,8,4);
        layout->setSpacing(3);
        auto *bar=new QHBoxLayout;
        bar->setSpacing(1);
        layout->addLayout(bar);
        title=new QLabel(this);
        title->setObjectName("openGateMarkerBoxHandle");
        title->setTextFormat(Qt::PlainText);
        title->setStyleSheet("color:#e4e5e8; background:transparent; padding-left:5px;");
        title->setMinimumWidth(12);
        title->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        title->setFixedHeight(24);
        title->setCursor(Qt::OpenHandCursor);
        title->installEventFilter(this);
        auto *close=new MarkerBoxControl(this,MarkerBoxControl::Close,"Close Marker Box");
        pin=new MarkerBoxControl(this,MarkerBoxControl::Timecode,"Pin to Timecode");
        above=new MarkerBoxControl(this,MarkerBoxControl::KeepAbove,"Float Above Panels");
        bar->addWidget(close);
        bar->addWidget(pin);
        bar->addWidget(above);
        bar->addWidget(title,1);
        connect(close,&QToolButton::clicked,this,[this]{if(dismissed)dismissed();});
        connect(pin,&QToolButton::clicked,this,[this](bool checked){
            engage();
            if(place)place(checked?Placement::Pinned:Placement::Unpinned);
        });
        connect(above,&QToolButton::clicked,this,[this](bool checked){
            engage();
            if(place)place(checked?Placement::Floating:mode);
        });
        auto *menu=new QMenu(this);
        menu->setProperty("unboundOwnMenu",true);
        setContextMenuPolicy(Qt::CustomContextMenu);
        connect(this,&QWidget::customContextMenuRequested,this,[this,menu](QPoint at){menu->popup(mapToGlobal(at));});
        connect(menu,&QMenu::aboutToShow,this,[this,menu]{
            engage();
            menu->clear();
            if(!place)return;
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
                connect(choice,&QAction::triggered,this,[this,name](bool on){if(selectField)selectField(name,on);});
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
        body->setStyleSheet("QTextEdit { background:#191a1d; color:#f5f5f6; border:1px solid #101114; padding:3px; }");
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
        editor->changed=[this](const MarkerText &text){content.text=text;refreshFields();};
        editor->done=[this]{body->show();refreshFields();};
        editor->commit=[this](const MarkerText &before,const MarkerText &next){commit(before,next);};
        layout->addWidget(editor,1);
        auto *grip=new MarkerBoxGrip(this);
        grip->setObjectName("openGateMarkerBoxSize");
        layout->addWidget(grip,0,Qt::AlignRight);
    }
    void showContent(const MarkerBoxContent &next,const QColor &accent) {
        if(editor->draft() && next.text==editor->draft()->first)return;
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
        const auto header=time.isEmpty()?content.text.name:time;
        if(title->text()!=header)title->setText(header);
        title->setToolTip(header);
    }
    void setPaint(const ColorPreset &paint) {
        if(swatch && *swatch==paint)return;
        swatch=paint;
        update();
    }
    void fitToText(int width,int maximumHeight) {
        // Measure with the actual body font, margins and available width.
        // This is done once, before the box is first shown.
        resize(width,maximumHeight);
        layout()->activate();
        body->document()->setTextWidth(body->viewport()->width());
        const int chrome=height()-body->viewport()->height();
        resize(width,qMin(maximumHeight,chrome+qCeil(body->document()->size().height())));
    }
    void readOnlyPreview() {
        for(auto *control:findChildren<MarkerBoxControl *>())control->hide();
        setCursor(Qt::ArrowCursor);
        title->unsetCursor();
        body->viewport()->unsetCursor();
        findChild<QWidget *>("openGateMarkerBoxSize")->hide();
    }
    void attach(QWidget *surface,Placement next,bool floating) {
        const auto size=this->size();
        const auto global=mapToGlobal({});
        auto flags=floating?Qt::WindowFlags(Qt::Tool|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint):Qt::WindowFlags(Qt::Widget);
        auto *parent=floating?surface->window():surface;
        if(parentWidget()!=parent || isWindow()!=floating) {
            setParent(parent,flags);
            resize(size);
            move(floating?global:parent->mapFromGlobal(global));
        }
        mode=next;
        above->setChecked(floating);
        above->setToolTip(floating?"Return to Timeline":"Float Above Panels");
        pin->setChecked(next==Placement::Pinned);
        pin->setToolTip(next==Placement::Pinned?"Unpin from timecode":"Pin to timecode");
    }
    bool keepAbove() const {return above->isChecked();}
    auto draft() const {return editor->draft();}
    void finishEdit(bool save) {editor->finish(save);}
    bool moving() const {return dragging;}
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(),QColor("#1f2025"));
        const auto brush=swatch?ColorPresetPaint{}.brush(*swatch,rect()):QBrush(color);
        painter.setOpacity(.16);
        painter.fillRect(rect(),brush);
        painter.setOpacity(1.);
        painter.fillRect(QRect(0,0,3,height()),brush);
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
        if(object!=this && object!=title && (!body || object!=body->viewport()))return false;
        if(!place && !engaged)return false;
        const auto type=event->type();
        if(type==QEvent::MouseButtonDblClick && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) {
            engage();
            press.reset();
            dragging=false;
            static_cast<QWidget *>(object)->setCursor(Qt::OpenHandCursor);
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
            engage();
            press=mouse->globalPos();
            static_cast<QWidget *>(object)->setCursor(Qt::ClosedHandCursor);
            offset=*press-mapToGlobal({});
            raise();
            return true;
        }
        if(!press)return false;
        if(!dragging && (mouse->globalPos()-*press).manhattanLength()>=QApplication::startDragDistance()) {
            dragging=true;
            clearMask();
        }
        const auto global=mouse->globalPos()-offset;
        if(dragging)moveTo(isWindow()?global:parentWidget()->mapFromGlobal(global));
        if(type==QEvent::MouseButtonRelease && mouse->button()==Qt::LeftButton) {
            press.reset();
            const bool moved=dragging;
            dragging=false;
            static_cast<QWidget *>(object)->setCursor(Qt::OpenHandCursor);
            if(moved && dropped)dropped(global);
        }
        return true;
    }
private:
    void engage() {
        if(auto first=std::exchange(engaged,{}))first();
    }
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
    std::optional<QPoint> press;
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
