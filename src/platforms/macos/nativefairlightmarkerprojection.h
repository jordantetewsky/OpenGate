// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkeridentity.h"
#include "nativefairlightpixmap.h"
#include "../../core/markerpaintlayer.h"
#include <QStyle>

namespace Unbound {
// Native clip fills arrive in renderer space. Retain just their bounds for
// the current canvas so a ruler line can pass behind audio and video clips.
class NativeFairlightMarkerProjection {
public:
    static void begin(QWidget *canvas) {
        if(!canvas || canvas->objectName()!="FL Timeline")return;
        auto &frame=current();
        frame.canvas=canvas;
        frame.clips={};
    }
    static void clip(const MacNativeFairlightPixmap::Rect &bounds) {
        auto &frame=current();
        if(!frame.canvas || !frame.canvas->isVisible())return;
        const QRectF area(bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top);
        if(area.isValid() && area.width()<100000 && area.height()<100000)
            frame.clips+=area.intersected(frame.canvas->rect()).toAlignedRect();
    }
    static std::optional<MarkerAnchor> target(QWidget *canvas,const QString &timeline) {
        const auto range=MacNativeMarkerIdentity::fairlight(canvas);
        auto *main=resolveMainWindow();
        if(!main)return {};
        const auto selected=MacNativeFairlightClipIdentity::selectedClips(main->findChild<QWidget *>("WStackPage_Audio"));
        if(!range || !selected || selected->size()>1)return {};
        const auto id=selected->isEmpty()?QString{}:selected->first().id;
        return MarkerAnchor{timeline,id,range->frame};
    }
    static MarkerPresentation collect(QWidget *canvas,const QString &timeline,MarkerPaintStore &store) {
        MarkerPresentation result;
        result.fairlight=true;
        const auto range=MacNativeMarkerIdentity::fairlight(canvas);
        if(!range)return result;
        const auto page=resolveMainWindow();
        auto *controls=page?page->findChild<QWidget *>("FL TrackControls"):nullptr;
        if(!controls || !controls->isVisible())return result;
        const auto top=canvas->mapFromGlobal(controls->mapToGlobal({0,0})).y();
        if(top<10 || top>=canvas->height())return result;
        result.tracks=canvas->rect();
        result.tracks.setTop(top);
        const int cursor=qRound(range->x(range->frame,canvas->width()));
        result.playhead=QRect(cursor-2,0,5,canvas->height());
        const auto *lines=page->findChild<QAction *>("timelineViewOptionsShowMarkerLine");
        result.fairlightLines=!lines || !lines->isCheckable() || lines->isChecked();
        if(current().canvas==canvas)result.clips=current().clips;
        const auto extent=canvas->style()->pixelMetric(QStyle::PM_SmallIconSize,nullptr,canvas);
        const qreal height=qMin(qreal(top),extent*.82);
        const qreal width=height*.8;
        for(const auto &anchor:store.anchors(timeline)) {
            if(!anchor.clip.isEmpty())continue;
            const auto x=range->x(anchor.frame,canvas->width());
            if(x<0 || x>canvas->width())continue;
            result.markers.append({anchor,QRectF(x-width*.5,top-height,width,height),{}});
        }
        return result;
    }
private:
    struct Frame {QPointer<QWidget> canvas;QRegion clips;};
    static Frame &current(){static Frame value;return value;}
};
}
