// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxsession.h"
#include "markerboxinput.h"
#include <QApplication>
#include <QCursor>
#include <QHelpEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QTimer>
#include <QToolTip>
#include <QtMath>

namespace Unbound {
// A new box transfers to the session on first interaction. An existing box
// retains its placement while a transient preview supplies the drag handle.
class MarkerHover : public QObject {
public:
    std::function<void(const MarkerProjection &,MarkerBox *)> grabbed;
    std::function<MarkerBoxContent(const MarkerProjection &)> content;
    std::function<void(const MarkerAnchor &,const QString &)> timestamp;
    explicit MarkerHover(MarkerPaintLayer &layer,MarkerBoxSession &session):QObject(&layer),layer(layer),session(session) {
        timer.setSingleShot(true);
        timer.setInterval(180);
        connect(&timer,&QTimer::timeout,this,[this]{showPreview();});
        leave.setSingleShot(true);
        leave.setInterval(450);
        connect(&leave,&QTimer::timeout,this,[this]{
            if(!target || (box && box->moving()))return;
            const auto at=surface()->mapFromGlobal(QCursor::pos());
            if(box && box->geometry().contains(at))return;
            if(!target->head.contains(at) && !target->visibleDuration.contains(at))dismiss();
        });
        MarkerBoxInput::attach(surface());
        qApp->installEventFilter(this);
    }
    ~MarkerHover() override {
        if(qApp)qApp->removeEventFilter(this);
        if(concealed)restoreOpacity(*concealed);
        delete box.data();
    }
    void refresh() {
        if(!target)return;
        const auto matches=[this](const MarkerProjection &marker) {
            return marker.anchor.timeline==target->anchor.timeline && marker.anchor.key()==target->anchor.key();
        };
        auto current=layer.markerAt(surface()->mapToGlobal(point));
        if(box && (!current || !matches(*current))) {
            // A repaint can shift a small point head out from under the
            // original hover coordinate while the pointer crosses to the box.
            current.reset();
            for(const auto &marker:layer.current().markers) {
                if(matches(marker) && (!marker.head.isEmpty() || !marker.visibleDuration.isEmpty())) {
                    current=marker;
                    break;
                }
            }
        }
        if(!current || !matches(*current))dismiss();
        else if(!sameMarker(*current)) {
            // Preserve tooltip-only text across redraws, but take live timing,
            // geometry and swatches from the new marker projection.
            const auto previous=target->text;
            *target=*current;
            if(target->text.time.isEmpty())target->text.time=previous.time;
            if(target->text.name.isEmpty() && target->text.notes.isEmpty()) {
                target->text.name=previous.name;
                target->text.notes=previous.notes;
            }
            if(box) {
                display();
                box->setPaint(layer.boxPaint(*target));
            }
        }
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        auto *widget=qobject_cast<QWidget *>(object);
        const bool press=type==QEvent::MouseButtonPress || type==QEvent::MouseButtonDblClick;
        // Qt delivers the window event before it resolves the receiving widget.
        // Only the widget event can distinguish an outside click from a grab.
        if(press && !widget)return false;
        if(box && widget==surface() && press &&
           MarkerBoxInput::hit(widget,static_cast<QMouseEvent *>(event)->pos())) {
            leave.stop();
            return false;
        }
        if(box && widget && (widget==box || box->isAncestorOf(widget))) {
            if(type==QEvent::Leave && widget==box)deferLeave();
            if(type==QEvent::Enter || type==QEvent::MouseMove)leave.stop();
            return false;
        }
        if(type==QEvent::ApplicationDeactivate || press || type==QEvent::KeyPress || type==QEvent::DragEnter) {
            if(target)dismiss();
            return false;
        }
        // Resolve can reuse the tooltip and paint it without another Show.
        // Consume that first paint too, before a black popup can cover the box.
        if(widget && (type==QEvent::Paint || type==QEvent::Show || type==QEvent::Resize ||
                      type==QEvent::Move || type==QEvent::Hide) &&
           widget->windowType()==Qt::ToolTip)return filterNative(*widget,type);
        if(type!=QEvent::MouseMove && type!=QEvent::ToolTip && type!=QEvent::Leave &&
           type!=QEvent::Hide && type!=QEvent::Resize && type!=QEvent::Wheel)return false;
        if(!widget)return false;
        if(widget!=surface())return false;
        if(type==QEvent::Leave) {
            deferLeave();
            return false;
        }
        if(type==QEvent::Resize && box && previewSize==surface()->size())return false;
        if(type==QEvent::Hide || type==QEvent::Resize || type==QEvent::Wheel) {
            dismiss();
            return false;
        }
        if(type==QEvent::MouseMove) {
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(box && box->moving())return false;
            if(box && box->geometry().contains(mouse->pos())) {
                leave.stop();
                return true;
            }
            if(mouse->buttons()!=Qt::NoButton)dismiss();
            else track(mouse->pos());
        }
        if(type==QEvent::ToolTip) {
            const auto at=static_cast<QHelpEvent *>(event)->pos();
            track(at);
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
    MarkerBoxSession &session;
    QPointer<MarkerBox> box;
    QPointer<QWidget> concealed;
    qreal originalOpacity=1.;
    QTimer timer;
    QTimer leave;
    std::optional<MarkerProjection> target;
    QPoint point;
    QSize previewSize;
    QWidget *surface() const {return layer.parentWidget();}
    void display() {
        const auto data=content?content(*target):MarkerBoxContent{target->text,{{"End TC",target->endTime}}};
        box->showContent(data,layer.accent(*target));
    }
    bool sameMarker(MarkerProjection marker) const {
        if(marker.text.time.isEmpty())marker.text.time=target->text.time;
        if(marker.text.name.isEmpty() && marker.text.notes.isEmpty())marker.text=target->text;
        return marker==*target;
    }
    void dismiss() {
        target.reset();
        timer.stop();
        leave.stop();
        if(box) {
            box->hide();
            box->deleteLater();
            box=nullptr;
        }
    }
    void deferLeave() {
        if(!target)return;
        if(!box)dismiss();
        else if(!leave.isActive())leave.start();
    }
    void track(QPoint at) {
        const auto marker=layer.markerAt(surface()->mapToGlobal(at));
        if(!marker) {
            deferLeave();
            return;
        }
        leave.stop();
        if(target && marker->anchor.timeline==target->anchor.timeline &&
           marker->anchor.key()==target->anchor.key())return;
        dismiss();
        point=at;
        target=marker;
        if(auto *existing=session.existing(marker->anchor);existing && target->text==MarkerText{})
            target->text=existing->text();
        if(!(target->text==MarkerText{}))timer.start();
    }
    bool filterNative(QWidget &widget,QEvent::Type type) {
        if(type==QEvent::Hide) {
            restoreOpacity(widget);
            return false;
        }
        if(!surface()->isVisible())return false;
        if(session.dragging() || (box && box->moving())) {
            hideNative(&widget);
            return true;
        }
        if(!target && type!=QEvent::Move)track(surface()->mapFromGlobal(QCursor::pos()));
        if(!target) {
            restoreOpacity(widget);
            return false;
        }
        const auto *label=qobject_cast<QLabel *>(&widget);
        const auto raw=label?label->text():QToolTip::text();
        const auto text=MarkerText::fromTooltip(raw);
        const bool matching=!text.time.isEmpty() &&
            (target->text.time.isEmpty() || target->text.time==text.time) &&
            (target->text.name.isEmpty() || target->text.name==text.name);
        if((box || session.existing(target->anchor)) && (raw.isEmpty() || matching)) {
            if(!box && matching && !target->text.time.isEmpty() && type!=QEvent::Paint)showPreview();
            hideNative(&widget);
            return true;
        }
        if(!matching)restoreOpacity(widget);
        // A reused native tooltip can paint before Show or Resize. The
        // first paint must take the same verified handoff as a new tooltip.
        return type!=QEvent::Move && replaceNative(widget,text);
    }
    void restoreOpacity(QWidget &widget) {
        if(concealed!=&widget)return;
        concealed=nullptr;
        widget.setWindowOpacity(originalOpacity);
    }
    void hideNative(QWidget *widget) {
        // A blocked paint can still leave an opaque native window on screen.
        // Conceal it before the first frame and restore it on hide or reuse.
        if(concealed==widget)return;
        if(concealed)restoreOpacity(*concealed);
        concealed=widget;
        originalOpacity=widget->windowOpacity();
        widget->setWindowOpacity(0);
        QPointer<QWidget> popup=widget;
        const auto *label=qobject_cast<QLabel *>(widget);
        const auto text=label?label->text():QToolTip::text();
        QTimer::singleShot(0,this,[this,popup,text]{
            if(!popup || concealed!=popup)return;
            const auto *label=qobject_cast<QLabel *>(popup.data());
            if((label?label->text():QToolTip::text())==text)popup->hide();
            if(popup)restoreOpacity(*popup);
        });
    }
    bool replaceNative(QWidget &widget,const MarkerText &text) {
        if(text==MarkerText{})return false;
        if(!target->text.name.isEmpty() && target->text.name!=text.name)return false;
        if(!target->text.time.isEmpty() && target->text.time!=text.time)return false;
        target->text=text;
        if(timestamp)timestamp(target->anchor,text.time);
        hideNative(&widget);
        const auto anchor=target->anchor;
        const auto at=point;
        QTimer::singleShot(0,this,[this,anchor,text,at]{
            if(!target && surface()->isVisible())track(at);
            if(!target || target->anchor.timeline!=anchor.timeline || target->anchor.key()!=anchor.key())return;
            layer.helpText(anchor,text);
            target->text=text;
            if(box)display();
            else showPreview();
        });
        return true;
    }
    void showPreview() {
        if(!target || !surface()->isVisible() || box)return;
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
        if(width<230 || available<112)return;
        int left=target->duration.isEmpty()?qRound(bounds.left()):point.x();
        if(left+width>area.right()+1)left-=width;
        left=qBound(area.left(),left,area.right()+1-width);
        auto *original=session.existing(target->anchor);
        if(original && original->isVisible() && original->parentWidget()==surface() &&
           original->geometry().intersects(QRect(left,top,width,qMin(available,original->height())))) {
            const auto *handle=original->findChild<QLabel *>("openGateMarkerBoxHandle");
            if(handle && !handle->visibleRegion().isEmpty())return;
        }
        previewSize=surface()->size();
        box=session.createBox(surface());
        box->dismissed=[this]{dismiss();};
        if(original) {
            box->recoveryPreview([this,anchor=target->anchor,original=QPointer<MarkerBox>(original)](QPoint global){
                dismiss();
                session.repin(anchor,original,global);
            });
        } else if(grabbed && target->anchor.clip.isEmpty())box->engaged=[this]{
            const auto marker=*target;
            auto *current=box.data();
            target.reset();
            leave.stop();
            box=nullptr;
            grabbed(marker,current);
        };
        else box->readOnlyPreview();
        if(timestamp && !target->text.time.isEmpty())timestamp(target->anchor,target->text.time);
        display();
        box->setPaint(layer.boxPaint(*target));
        box->fitToText(width,available);
        box->move(left,top);
        box->show();
        box->raise();
    }
};
}
