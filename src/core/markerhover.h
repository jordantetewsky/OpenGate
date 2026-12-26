// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"
#include <QApplication>
#include <QCursor>
#include <QElapsedTimer>
#include <QHelpEvent>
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
        if(!target)return;
        const auto current=layer.markerAt(surface()->mapToGlobal(point));
        if(!current || !sameMarker(*current))dismiss();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        if(type==QEvent::ApplicationDeactivate || type==QEvent::MouseButtonPress ||
           type==QEvent::MouseButtonDblClick || type==QEvent::KeyPress || type==QEvent::DragEnter) {
            if(target)dismiss();
            return false;
        }
        if(type!=QEvent::MouseMove && type!=QEvent::ToolTip && type!=QEvent::Leave &&
           type!=QEvent::Hide && type!=QEvent::Resize && type!=QEvent::Wheel && type!=QEvent::Show)return false;
        auto *widget=qobject_cast<QWidget *>(object);
        if(!widget)return false;
        if(type==QEvent::Show && target && nativeHelp.isValid() && nativeHelp.elapsed()<250 &&
           widget->windowType()==Qt::ToolTip)
            return replaceNative(*widget);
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
            if(target->text==MarkerText{}) {
                nativeHelp.start();
                return false;
            }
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
    QElapsedTimer nativeHelp;
    QWidget *surface() const {return layer.parentWidget();}
    bool sameMarker(MarkerProjection marker) const {
        if(fromNativeHelp && marker.text==MarkerText{})marker.text=target->text;
        return marker==*target;
    }
    bool fromNativeHelp=false;
    void dismiss() {
        target.reset();
        fromNativeHelp=false;
        nativeHelp.invalidate();
        timer.stop();
        if(box)box->hide();
    }
    void deferLeave() {
        if(!target)return;
        QTimer::singleShot(0,this,[this]{
            if(!target)return;
            const auto at=surface()->mapFromGlobal(QCursor::pos());
            if(box && box->isVisible() && box->geometry().contains(at))return;
            if(!target->head.contains(at) && !target->visibleDuration.contains(at))dismiss();
        });
    }
    void track(QPoint at) {
        const auto marker=layer.markerAt(surface()->mapToGlobal(at));
        if(!marker) {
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
        const auto text=MarkerText::fromTooltip(QToolTip::text());
        if(text==MarkerText{})return false;
        nativeHelp.invalidate();
        target->text=text;
        fromNativeHelp=true;
        QPointer<QWidget> native=&widget;
        QTimer::singleShot(0,this,[this,native]{
            if(native)native->hide();
            showPreview();
        });
        return false;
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
        box->setStyleSheet("QTextEdit { background: #191a1f; padding: 9px 10px 9px 12px; border-left: 3px solid "+
                           layer.accent(*target).name()+"; }");
        auto *doc=box->document();
        doc->clear();
        target->text.write(*doc,surface()->font());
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
