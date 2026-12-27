// SPDX-License-Identifier: MIT
#pragma once
#include "timelineeditlaneselection.h"
#include "timelinecontentviewport.h"
#include <QApplication>
#include <QFrame>
#include <QMouseEvent>
#include <optional>
#include <utility>

namespace Unbound {
// Observe only the displayed timeline. Resolve still receives the original
// pointer event, including presses on the native controls inside a row.
class TimelineEditHeaderInput {
public:
    struct Row {
        QString key;
        QRect bounds;
        TimelineNativeTrackRows::Row native;
    };
    bool active() const {return press.has_value();}
    ~TimelineEditHeaderInput(){delete band.data();}

    void synchronize(QGraphicsView &root, QVector<Row> rows, QRect tracks, QRect blank) {
        auto *display=TimelineContentViewport::displayFor(&root);
        if(surface!=display || scene!=root.scene()) {
            press.reset();
            delete band.data();
        }
        view=&root;
        scene=root.scene();
        surface=display;
        this->rows=std::move(rows);
        this->tracks=tracks;
        if(!blank.isEmpty())blank.setRight(display->rect().right());
        this->blank=blank;
    }

    bool observe(QObject *receiver,const QMouseEvent &event,TimelineEditLaneSelection &selection) {
        if(!surface || receiver!=surface || !view || !scene || view->scene()!=scene)return false;
        const auto type=event.type();
        if(type==QEvent::MouseButtonPress) {
            press.reset();
            if(band)band->hide();
            if(event.button()!=Qt::LeftButton)return false;
            const auto key=hit(event.pos());
            if(key)press=Press{*key,event.globalPos(),event.modifiers()};
            return false;
        }
        if(!press || (type!=QEvent::MouseMove && type!=QEvent::MouseButtonRelease))return false;
        if(type==QEvent::MouseButtonRelease && event.button()!=Qt::LeftButton)return false;
        const bool moved=(event.globalPos()-press->origin).manhattanLength()>=QApplication::startDragDistance();
        if(moved && !press->sweeping && !press->key.isEmpty() && press->modifiers==Qt::NoModifier) {
            selection.beginSweep(press->key);
            press->sweeping=true;
        }
        if(press->sweeping) {
            showBand(event.pos());
            bool changed=false;
            for(const auto &row:rows)
                if(event.pos().y()>=row.bounds.top() && event.pos().y()<=row.bounds.bottom()) {
                    changed=selection.sweepTo(row.key);
                    break;
                }
            if(type==QEvent::MouseButtonRelease) {
                selection.endSweep();
                press.reset();
                if(band)band->hide();
            }
            return changed;
        }
        if(type!=QEvent::MouseButtonRelease)return false;
        const auto initial=std::exchange(press,{});
        const auto key=hit(event.pos());
        if(moved || !key || *key!=initial->key)return false;
        if(key->isEmpty()) {
            if(!selection.hasSelection())return false;
            selection.clear();
        } else selection.press(*key,initial->modifiers);
        return true;
    }

private:
    struct Press {
        QString key;
        QPoint origin;
        Qt::KeyboardModifiers modifiers;
        bool sweeping=false;
    };
    QPointer<QWidget> surface;
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    QPointer<QFrame> band;
    QVector<Row> rows;
    QRect tracks,blank;
    std::optional<Press> press;

    void showBand(QPoint point) {
        if(!band) {
            band=new QFrame(surface);
            band->setObjectName("openGateTrackSelectionBand");
            band->setAttribute(Qt::WA_TransparentForMouseEvents);
            band->setFocusPolicy(Qt::NoFocus);
            band->setStyleSheet("#openGateTrackSelectionBand { background:rgba(180,190,203,35); border:1px solid #9c9fa3; }");
        }
        QRect header;
        for(const auto &row:rows)header=header.united(row.bounds);
        const auto rect=QRect(surface->mapFromGlobal(press->origin),point).normalized().intersected(header);
        if(rect.isEmpty()){band->hide();return;}
        if(band->geometry()!=rect)band->setGeometry(rect);
        if(band->isHidden())band->show();
        band->raise();
    }

    // Null means the native item owns the point. An empty key is a click
    // away from a header. Only a verified row background can select a lane.
    std::optional<QString> hit(QPoint at) const {
        if(!surface->rect().contains(at))return {};
        for(const auto &row:rows) {
            if(!row.bounds.contains(at))continue;
            const auto &native=row.native;
            if(!native.section || !native.header || native.section->scene()!=scene)return {};
            auto *controls=qobject_cast<QGraphicsView *>(native.section->widget());
            if(!controls || !controls->scene() || controls->scene()!=native.header->scene())return {};
            const auto *host=dynamic_cast<TimelineContentViewport *>(view->parentWidget());
            const auto point=host?host->nativePoint(at):QPointF(at);
            const auto local=native.section->mapFromScene(view->mapToScene(point.toPoint()));
            const auto pixel=controls->viewport()->mapFrom(controls,local.toPoint());
            if(!controls->viewport()->rect().contains(pixel) || controls->viewport()->childAt(pixel))return {};
            for(auto *item:controls->items(pixel)) {
                if(item==native.header)return row.key;
                auto *object=item->toGraphicsObject();
                if(object && object->inherits("UiTiTrackLayerItem") &&
                   item->boundingRect().width()>=native.header->boundingRect().width()-4.)continue;
                if(qgraphicsitem_cast<QGraphicsProxyWidget *>(item) ||
                   qgraphicsitem_cast<QGraphicsTextItem *>(item) ||
                   qgraphicsitem_cast<QGraphicsSimpleTextItem *>(item) ||
                   item->acceptedMouseButtons().testFlag(Qt::LeftButton))return {};
            }
            return {};
        }
        if(tracks.contains(at) || blank.contains(at))return QString{};
        return {};
    }
};
}
