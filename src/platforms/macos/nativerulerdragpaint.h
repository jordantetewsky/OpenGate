// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkeridentity.h"
#include "../../core/timelineclipselection.h"
#include "../../core/markerpaintlayer.h"
#include "../../core/markerframeaxis.h"
#include <utility>

namespace Unbound {
// A mixed clip drag leaves the native ruler objects in their original scene
// positions until the drop. Only the moving artwork belongs on screen.
class NativeRulerDragPaint {
public:
    ~NativeRulerDragPaint() {restore();}
    static int pixelOffset(const MarkerFrameAxis &axis,qint64 steps) {
        if(!axis.valid || axis.step<=0 || !std::isfinite(axis.step))return 0;
        return qRound(qBound<qreal>(-INT_MAX,steps*axis.step,INT_MAX));
    }
    void suppress(QGraphicsScene *scene,const QSet<qint64> &frames) {
        if(!scene || !hidden.isEmpty())return;
        for(auto *item:scene->items()) {
            auto *object=item->toGraphicsObject();
            if(!object || !object->inherits("UiTiMarkerItem") || TimelineClipSelection::container(object))continue;
            const auto marker=MacNativeMarkerIdentity::editMarker(object);
            if(marker && frames.contains(marker->frame))hide(object);
        }
    }
    void hide(QGraphicsObject *object) {
        if(!object || !object->isVisible() || object->opacity()==0)return;
        hidden.append({object,object->opacity()});
        object->setOpacity(0);
    }
    void restore() {
        for(const auto &item:std::exchange(hidden,{}))
            if(item.object && item.object->opacity()==0)item.object->setOpacity(item.opacity);
    }
    static void project(MarkerPresentation &current,const QSet<qint64> &frames,int offset,bool duplicate) {
        const int originalCount=current.markers.size();
        for(int i=0;i<originalCount;++i) {
            auto &marker=current.markers[i];
            if(!marker.anchor.clip.isEmpty() || marker.paintSource || !frames.contains(marker.anchor.frame))continue;
            if(duplicate) {
                auto copy=marker;
                copy.translatePreview(offset,current.tracks);
                copy.floatingGlyph=true;
                current.markers.append(std::move(copy));
            } else {
                marker.translatePreview(offset,current.tracks);
                marker.floatingGlyph=true;
            }
        }
    }
private:
    struct Original {QPointer<QGraphicsObject> object; qreal opacity;};
    QVector<Original> hidden;
};
}
