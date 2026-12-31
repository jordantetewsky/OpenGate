// SPDX-License-Identifier: MIT
#pragma once
#include "nativeactivetimeline.h"
#include "../../core/timelineplayhead.h"
#include <QGraphicsView>
#include <QScrollBar>
#include <QUuid>
#include <cmath>

namespace Unbound {
// Resolve 21.1.1 and 21.2.2 ARM64. FrameChanged updates the scene's current BtRecFrame
// at +0x388 (0x1049ab734). The native ruler passes the same scene's sequence
// handle at +0x168 to its marker move. Read only verified live owners.
class NativeEditTiming {
public:
    struct Position {
        qint32 frame;
        double fraction;
        std::optional<qint64> whole() const {
            if(frame<0 || !std::isfinite(fraction) || std::abs(fraction)>=1.)return {};
            return qint64(frame);
        }
    };
    static QPointer<QObject> sequence(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types)return {};
        const auto handle=sceneHandle(view,*types);
        if(!handle)return {};
        using namespace MacNativeActiveTimeline;
        const auto sequence=weakTarget(handle,types->expiredMask);
        if(!sequence || pointerAt(sequence)!=types->slide+types->sequenceVtable)return {};
        return reinterpret_cast<QObject *>(sequence);
    }
    static QUuid sequenceId(QGraphicsView *view) {
        const auto owner=sequence(view);
        return owner?QUuid(owner->property("UniqueSequenceId").toString()):QUuid{};
    }
    // Only a verified active Edit scene may supply an edit command's cursor.
    static bool active(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || !view || !view->isVisible())return false;
        const auto handle=sceneHandle(view,*types);
        return handle && handle==MacNativeActiveTimeline::sequenceHandle(*types);
    }
    static std::optional<qint64> playhead(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline || !active(view))return {};
        return frame(*view);
    }
    static std::optional<qint64> displayedFrame(QGraphicsView *view) {
        if(!view || !view->isVisible() || !sequence(view))return {};
        return frame(*view);
    }
    static quintptr needleItem(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline ||
           !sceneHandle(view,*types))return 0;
        // The 21.1.1 ARM64 frame update at 0x104971460 loads the scene's
        // needle and sets its QGraphicsItem position at 0x10497147c.
        // Compare the subobject address only against live scene items.
        const auto owner=MacNativeActiveTimeline::pointerAt(quintptr(view->scene())+0x20);
        return owner?owner+0x10:0;
    }
    struct Ruler {
        qint64 frame;
        double offset,pixelsPerFrame;
    };
    static std::optional<Ruler> ruler(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline ||
           !sceneHandle(view,*types))return {};
        // 21.1.1 ARM64: the playhead path at 0x10497141c uses the
        // conversion at 0x104a57edc. The scene's ruler pointer at +0x68
        // owns the BtRecFrame at +0x290. Its scene back-reference at +0x38
        // supplies the scale at +0x398. The playhead then subtracts the
        // horizontal scrollbar value at 0x104971448.
        const auto scene=quintptr(view->scene());
        using MacNativeActiveTimeline::pointerAt;
        const auto ruler=pointerAt(scene+0x68);
        if(!ruler || pointerAt(ruler+0x38)!=scene || pointerAt(scene+0xa8)!=quintptr(view))return {};
        Position start{};
        double scale=0;
        if(!MacNativeImageVerification::copyMemory(ruler+0x290,&start,sizeof(start)) ||
           !MacNativeImageVerification::copyMemory(scene+0x398,&scale,sizeof(scale)) ||
           !std::isfinite(start.fraction) || std::abs(start.fraction)>=1 ||
           !std::isfinite(scale) || scale<=0 || scale>4096)return {};
        return Ruler{start.frame,-view->horizontalScrollBar()->value()-start.fraction*scale,scale};
    }
    static std::optional<TimelinePlayhead::Role> role(QGraphicsView *view) {
        using namespace MacNativeActiveTimeline;
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || !view || !view->isVisible())return {};
        const auto handle=sceneHandle(view,*types);
        if(!handle || !sequence(view))return {};
        // Follow the same source sequence and Source Timeline flag as the
        // native needle painter. A loaded clip alone does not imply Source.
        const bool baseline=types->layout==MacNativeColorDocumentTypes::Layout::Baseline;
        const auto sourceState=types->slide+(baseline?0x11d8eeec0ULL:0x11da07cf0ULL);
        const auto sourceFlag=types->slide+(baseline?0x11ded57c0ULL:0x11dfee9b0ULL);
        quint8 sourceMode=0;
        if(!copyMemory(sourceFlag,&sourceMode,sizeof(sourceMode)))return {};
        if(sourceMode==1) {
            const auto service=pointerAt(pointerAt(sourceState));
            const auto player=pointerAt(service?service+0x28:0);
            if(player && pointerAt(player+0x5d18)==handle)return TimelinePlayhead::Role::Source;
        }
        const auto program=sequenceHandle(*types);
        if(!program)return {};
        return handle==program?TimelinePlayhead::Role::Program:TimelinePlayhead::Role::Parked;
    }
private:
    static std::optional<qint64> frame(const QGraphicsView &view) {
        const auto scene=quintptr(view.scene());
        Position value{};
        if(!MacNativeImageVerification::copyMemory(scene+0x388,&value,sizeof(value)))return {};
        return value.whole();
    }
    static std::uintptr_t sceneHandle(QGraphicsView *view,const MacNativeColorDocumentTypes::Types &types) {
        using namespace MacNativeActiveTimeline;
        if(!view || !view->scene() || !qApp || QThread::currentThread()!=qApp->thread())return 0;
        const auto scene=quintptr(view->scene());
        const auto table=types.layout==MacNativeColorDocumentTypes::Layout::Baseline?0x11d475f20ULL:
                         types.layout==MacNativeColorDocumentTypes::Layout::Studio2122?0x11d590c78ULL:0;
        if(!table || pointerAt(scene)!=types.slide+table)return 0;
        return pointerAt(scene+0x168);
    }
    static_assert(sizeof(Position)==16,"Resolve ARM64 frame layout");
};
}
