// SPDX-License-Identifier: MIT
#pragma once
#include "timelinenativetrackrows.h"
#include <QGraphicsView>
#include <QGraphicsProxyWidget>
#include <QGraphicsObject>
#include <QScrollBar>
#include <QVector>
#include <QRegion>
#include <QtMath>

namespace Unbound {
// Native section/row geometry and one inverse presentation map. Header content
// can shrink independently; track row positions and heights always stay shared.
struct TimelineTrackHeaderLayout {
    struct Slice { QRectF source, target;bool background=false; };
    double nativeWidth=0.,width=0.,nominalWidth=0.,offset=0.,ratio=1.,scrollAway=0.;
    double minimumBodyWidth=32.,minimumHeight=0.,nativePan=0.,footerControlsWidth=0.;
    bool pinned=true;
    QRectF horizontalBar,footer;
    QSizeF sourceSize,targetSize;
    QVector<QRectF> headerRows;
    QVector<TimelineNativeTrackRows::Row> nativeHeaderRows;
    QVector<double> sectionTops;
    double firstTrackTop=0.;

    static bool isType(QGraphicsItem *item,const char *type) {
        auto object=item?item->toGraphicsObject():nullptr;return object && object->inherits(type);
    }
    static TimelineTrackHeaderLayout discover(QGraphicsView *view) {
        if (!view || !view->scene()) return {};
        return discover(view, view->scene()->items());
    }
    static TimelineTrackHeaderLayout discover(QGraphicsView *view,const QList<QGraphicsItem *> &items) {
        TimelineTrackHeaderLayout result;if(!view || !view->scene())return result;
        result.sourceSize=view->viewport()->size();result.firstTrackTop=view->viewport()->height();
        double trackMinimum=0.,separators=0.;
        for(auto item:items) {
            if(!item->isVisible())continue;
            if(isType(item,"UiTiSequenceSceneSplitterHandle"))separators+=item->boundingRect().height();
            if(isType(item,"UiTiScrollBarItem")) {
                const auto bounds=view->viewportTransform().mapRect(item->sceneBoundingRect());
                if(bounds.width()>bounds.height()*4 && bounds.bottom()>=view->viewport()->height()-24)result.horizontalBar=bounds;
            }
            auto proxy=qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
            auto nested=proxy?qobject_cast<QGraphicsView *>(proxy->widget()):nullptr;
            if(!nested)continue;
            const auto bounds=view->viewportTransform().mapRect(proxy->sceneBoundingRect());
            if(nested->objectName().endsWith("TracksView") && proxy->size().height()>0.) {
                result.sectionTops.append(bounds.top());
                const auto minimum=proxy->effectiveSizeHint(Qt::MinimumSize);
                result.minimumBodyWidth=qMax(result.minimumBodyWidth,minimum.width());
                trackMinimum+=qMax(32.,minimum.height());result.firstTrackTop=qMin(result.firstTrackTop,bounds.top());
                result.nativePan=qMax(result.nativePan,qMax(0.,nested->mapToScene(nested->viewport()->rect()).boundingRect().left()-nested->sceneRect().left()));
            }
            if(!nested->scene() || !nested->objectName().endsWith("TrackControlsView") || qAbs(bounds.left())>2 || bounds.width()<40)continue;
            result.nativeWidth=qMax(result.nativeWidth,bounds.width());
            const auto rows=TimelineNativeTrackRows::inSection(*view,*proxy,*nested,bounds);
            for(const auto &row:rows)result.headerRows.append(row.viewportBounds);
            result.nativeHeaderRows+=rows;
            if(rows.isEmpty() && !bounds.isEmpty())result.headerRows.append(bounds);
        }
        if(trackMinimum>0.)result.minimumHeight=result.firstTrackTop+trackMinimum+separators+result.horizontalBar.height();
        return result;
    }
    QPointer<QGraphicsObject> nativeHeaderAt(const QPointF &presented) const {
        if(presented.x()<0. || presented.x()>=width || presented.y()<0. ||
           presented.y()>=footer.top())return {};
        // Header contents can be scaled inside a row. The row y-position is
        // shared with the lane and does not move with header controls.
        return TimelineNativeTrackRows::hit(nativeHeaderRows,{toNative(presented).x(),presented.y()});
    }
    void configure(QSizeF target,double requestedWidth,double requestedOffset,bool pin,double footerHeight=0.,
                   double headerRatio=1.,double minimumFooter=0.,double footerControls=0.) {
        targetSize=target;ratio=qBound(.0001,headerRatio,1.);pinned=pin;footerControlsWidth=footerControls;
        const auto height=qBound(0.,footerHeight>0.?footerHeight:horizontalBar.height(),target.height());
        footer=QRectF(0,target.height()-height,target.width(),height);
        const double maximum=qMax(0.,qMin(nativeWidth*ratio,target.width()-minimumBodyWidth));
        nominalWidth=qBound(qMin(qMax(40.*ratio,minimumFooter),maximum),
            (requestedWidth>0.?requestedWidth:nativeWidth)*ratio,maximum);
        scrollAway=pinned?0.:qMin(nominalWidth,nativePan*ratio);width=nominalWidth-scrollAway;
        offset=qBound(0.,requestedOffset,maximumOffset());
    }
    double maximumOffset() const {return qMax(0.,nativeWidth-nominalWidth/ratio);}
    bool needsNewFrame() const {
        // Bound the unpainted strip during a long expansion. The retained
        // image covers the existing area exactly, including during a shrink.
        const double body=sourceSize.width()-nativeWidth;
        const double bottom=horizontalBar.isEmpty()?sourceSize.height():horizontalBar.top();
        constexpr double maximumExpansion=1.0+1.0/8.0;
        return targetSize.width()-width>body*maximumExpansion || footer.top()>bottom*maximumExpansion;
    }
    QPointF toNative(QPointF point) const {
        return toNative(point, slices());
    }
    QPointF toNative(QPointF point, const QVector<Slice> &parts) const {
        for(auto it=parts.crbegin();it!=parts.crend();++it)if(it->target.contains(point) && !it->target.isEmpty()) {
            if(it->background)return {nativeWidth-1,it->source.top()+(point.y()-it->target.top())*it->source.height()/it->target.height()};
            return it->source.topLeft()+QPointF((point.x()-it->target.x())*it->source.width()/it->target.width(),
                                              (point.y()-it->target.y())*it->source.height()/it->target.height());
        }
        if(point.x()>=width)point.rx()+=nativeWidth-width;
        return point;
    }
    QRegion presentationDamage(const QRectF &native,double scale) const {
        return presentationDamage(native, scale, slices());
    }
    QRegion presentationDamage(const QRectF &native,double scale,const QVector<Slice> &parts) const {
        return project(native,scale,parts,true);
    }
    QRegion project(const QRectF &native,double scale,const QVector<Slice> &parts,bool damage) const {
        QRegion result;
        for(const auto &slice:parts) {
            const auto hit=native.intersected(slice.source);if(hit.isEmpty() || slice.source.isEmpty())continue;
            if(slice.background){
                if(damage)result+=QRectF(slice.target.topLeft()*scale,slice.target.size()*scale).toAlignedRect();
                continue;
            }
            const double x=slice.target.width()/slice.source.width(),y=slice.target.height()/slice.source.height();
            const auto at=slice.target.topLeft()+QPointF((hit.left()-slice.source.left())*x,(hit.top()-slice.source.top())*y);
            const auto pixels=QRectF(at*scale,QSizeF(hit.width()*x*scale,hit.height()*y*scale)).toAlignedRect();
            result+=damage?pixels.adjusted(-2,-2,2,2):pixels;
        }
        return result;
    }
    QVector<Slice> slices() const {
        QVector<Slice> result;
        const double bottom=horizontalBar.isEmpty()?footer.top():qMin(footer.top(),horizontalBar.top());
        const QRectF header(0,0,width,bottom);
        if(width>0. && bottom>0.) {
            // Background color comes from the native row raster; no strip of
            // text/button pixels is stretched to fill the unused row height.
            result.append({QRectF(0,0,nativeWidth,bottom),header,true});
            auto row=[&](QRectF source,bool timecode=false) {
                if(source.isEmpty())return;
                QRectF target(0,source.top()+(timecode?source.height()*(1-ratio)*.5:0.),width,source.height()*ratio);
                const auto clipped=target.intersected(header);if(clipped.isEmpty())return;
                source.setX(offset+scrollAway/ratio);source.setWidth(width/ratio);
                source.setTop(source.top()+(clipped.top()-target.top())/ratio);
                source.setHeight(clipped.height()/ratio);result.append({source,clipped});
            };
            row(QRectF(0,0,nativeWidth,qMin(bottom,firstTrackTop)),true);
            for(const auto &native:headerRows) {
                const auto bounds=native.intersected(QRectF(0,0,nativeWidth,bottom));
                if(!bounds.isEmpty())result.append({bounds,QRectF(0,bounds.top(),width,bounds.height()),true});
                row(native);
            }
        }
        const double bodyWidth=qMax(0.,qMin(targetSize.width()-width,sourceSize.width()-nativeWidth));
        result.append({QRectF(nativeWidth,0,bodyWidth,bottom),QRectF(width,0,bodyWidth,bottom)});
        if(!horizontalBar.isEmpty()) {
            const auto left=qMax(width,footerControlsWidth);
            result.append({horizontalBar,QRectF(left,footer.top(),qMax(0.,targetSize.width()-left),footer.height())});
        }
        return result;
    }
};
}
