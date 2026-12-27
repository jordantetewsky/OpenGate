// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"
#include <QApplication>
#include <QCursor>
#include <QHelpEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QScrollBar>
#include <QTextEdit>
#include <QTimer>
#include <QToolTip>
#include <QtMath>

namespace Unbound {
// A child of the visible timeline keeps the preview inside the panel, even
// when the sequence is scaled or detached. Only the preview accepts scrolling.
class MarkerHover : public QObject {
public:
    std::function<void(const MarkerProjection &,QPoint)> grabbed;
    std::function<void(const MarkerAnchor &,const QString &)> timestamp;
    std::function<bool(const MarkerAnchor &)> alreadyOpen;
    explicit MarkerHover(MarkerPaintLayer &layer):QObject(&layer),layer(layer) {
        timer.setSingleShot(true);
        timer.setInterval(180);
        connect(&timer,&QTimer::timeout,this,[this]{showPreview();});
        qApp->installEventFilter(this);
    }
    ~MarkerHover() override {
        if(qApp)qApp->removeEventFilter(this);
        delete box.data();
    }
    void refresh() {
        if(!target || press)return;
        const auto current=layer.markerAt(surface()->mapToGlobal(point));
        if(!current || !sameMarker(*current))dismiss();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        if(grabbed && target && target->anchor.clip.isEmpty() && box &&
           (object==box || object==box->viewport()) &&
           (type==QEvent::MouseButtonPress || type==QEvent::MouseButtonRelease || type==QEvent::MouseMove)) {
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(type==QEvent::MouseButtonPress && mouse->button()==Qt::LeftButton) {
                press=mouse->globalPos();
                offset=*press-box->mapToGlobal({});
                return true;
            }
            if(press) {
                const auto position=mouse->globalPos()-offset;
                if((mouse->globalPos()-*press).manhattanLength()>=QApplication::startDragDistance())dragging=true;
                if(type==QEvent::MouseButtonRelease) {
                    if(dragging) {
                        const auto marker=*target;
                        dismiss();
                        grabbed(marker,position);
                    } else press.reset();
                } else if(dragging)box->move(surface()->mapFromGlobal(position));
                return true;
            }
        }
        if(type==QEvent::ApplicationDeactivate || type==QEvent::MouseButtonPress ||
           type==QEvent::MouseButtonDblClick || type==QEvent::KeyPress || type==QEvent::DragEnter) {
            if(target)dismiss();
            return false;
        }
        if(type!=QEvent::MouseMove && type!=QEvent::ToolTip && type!=QEvent::Leave &&
           type!=QEvent::Hide && type!=QEvent::Resize && type!=QEvent::Wheel && type!=QEvent::Show)return false;
        auto *widget=qobject_cast<QWidget *>(object);
        if(!widget)return false;
        // Resolve also calls showText directly from a graphics hover signal,
        // before Qt sends a ToolTip event. A reused label can just resize.
        if((type==QEvent::Show || type==QEvent::Resize) && widget->windowType()==Qt::ToolTip) {
            if(!target && surface()->isVisible())track(surface()->mapFromGlobal(QCursor::pos()));
            if(target && replaceNative(*widget))return true;
        }
        if(box && (widget==box || box->isAncestorOf(widget))) {
            if(type==QEvent::Leave && widget==box)deferLeave();
            return false;
        }
        if(widget!=surface())return false;
        if(type==QEvent::Leave) {
            deferLeave();
            return false;
        }
        if(type==QEvent::Hide || type==QEvent::Resize || type==QEvent::Wheel) {
            dismiss();
            return false;
        }
        if(type==QEvent::MouseMove) {
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(mouse->buttons()!=Qt::NoButton)dismiss();
            else track(mouse->pos());
        }
        if(type==QEvent::ToolTip) {
            track(static_cast<QHelpEvent *>(event)->pos());
            if(!target)return false;
            if(target->text==MarkerText{})return false;
            showPreview();
            event->accept();
            return true;
        }
        return false;
    }
private:
    MarkerPaintLayer &layer;
    QPointer<QTextEdit> box;
    QTimer timer;
    std::optional<MarkerProjection> target;
    QPoint point;
    std::optional<QPoint> press;
    QPoint offset;
    bool dragging=false;
    QWidget *surface() const {return layer.parentWidget();}
    bool sameMarker(MarkerProjection marker) const {
        if(marker.text.time.isEmpty())marker.text.time=target->text.time;
        if(marker.text.name.isEmpty() && marker.text.notes.isEmpty())marker.text=target->text;
        return marker==*target;
    }
    void dismiss() {
        press.reset();
        dragging=false;
        target.reset();
        timer.stop();
        if(box)box->hide();
    }
    void deferLeave() {
        if(!target)return;
        QTimer::singleShot(0,this,[this]{
            if(!target || press)return;
            const auto at=surface()->mapFromGlobal(QCursor::pos());
            if(box && box->isVisible() && box->geometry().contains(at))return;
            if(!target->head.contains(at) && !target->visibleDuration.contains(at))dismiss();
        });
    }
    void track(QPoint at) {
        const auto marker=layer.markerAt(surface()->mapToGlobal(at));
        if(!marker || (alreadyOpen && alreadyOpen(marker->anchor))) {
            if(target)dismiss();
            return;
        }
        if(target && sameMarker(*marker))return;
        dismiss();
        point=at;
        target=marker;
        if(!(target->text==MarkerText{}))timer.start();
    }
    bool replaceNative(QWidget &widget) {
        const auto *label=qobject_cast<QLabel *>(&widget);
        const auto text=MarkerText::fromTooltip(label?label->text():QToolTip::text());
        if(text==MarkerText{})return false;
        if(!target->text.name.isEmpty() && target->text.name!=text.name && target->text.notes!=text.notes)return false;
        target->text=text;
        if(timestamp)timestamp(target->anchor,text.time);
        QPointer<QWidget> native=&widget;
        const auto anchor=target->anchor;
        const auto at=point;
        QTimer::singleShot(0,this,[this,native,anchor,text,at]{
            if(native)native->hide();
            QToolTip::hideText();
            if(!target && surface()->isVisible())track(at);
            if(!target || target->anchor.timeline!=anchor.timeline || target->anchor.key()!=anchor.key())return;
            layer.helpText(anchor,text);
            target->text=text;
            if(box && box->isVisible())box->hide();
            showPreview();
        });
        return true;
    }
    void showPreview() {
        if(!target || !surface()->isVisible() || (box && box->isVisible()))return;
        timer.stop();
        auto area=surface()->rect();
        const auto tracks=layer.current().tracks;
        if(!tracks.isEmpty()) {
            area.setLeft(tracks.left());
            area.setBottom(tracks.bottom());
        }
        const auto bounds=target->duration.isEmpty()?target->head:target->visibleDuration;
        const int top=qCeil(bounds.bottom());
        const int width=qMin(320,area.width());
        const int available=area.bottom()-top+1;
        if(width<72 || available<30)return;
        if(!box) {
            box=new QTextEdit(surface());
            box->setObjectName("openGateMarkerPreview");
            box->setReadOnly(true);
            box->setFocusPolicy(Qt::NoFocus);
            box->setTextInteractionFlags(Qt::NoTextInteraction);
            box->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            box->setFrameShape(QFrame::NoFrame);
        }
        box->viewport()->setCursor(grabbed && target->anchor.clip.isEmpty()?Qt::OpenHandCursor:Qt::ArrowCursor);
        box->setStyleSheet("QTextEdit { background: #191a1f; padding: 9px 10px 9px 12px; border-left: 3px solid "+
                           layer.accent(*target).name()+"; }");
        auto *doc=box->document();
        doc->clear();
        auto text=target->text;
        if(timestamp && !text.time.isEmpty())timestamp(target->anchor,text.time);
        if(!text.time.isEmpty() && !target->endTime.isEmpty())text.time+="  –  "+target->endTime;
        text.write(*doc,surface()->font());
        doc->setTextWidth(width-26);
        const auto height=qMin(available,qCeil(doc->size().height())+20);
        int left=target->duration.isEmpty()?qRound(bounds.left()):point.x();
        if(left+width>area.right()+1)left-=width;
        left=qBound(area.left(),left,area.right()+1-width);
        box->setGeometry(left,top,width,height);
        box->show();
        box->raise();
        box->verticalScrollBar()->setValue(0);
    }
};
}
