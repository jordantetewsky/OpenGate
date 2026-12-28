// SPDX-License-Identifier: MIT
#pragma once
#include "nativeactivetimeline.h"
#include "nativeclipcolorrecord.h"
#include <QGraphicsView>
#include <QApplication>
#include <QUuid>
#include <cmath>

namespace Unbound {
// Resolve 21.1.1 ARM64. FrameChanged updates the scene's current BtRecFrame
// at +0x388 (0x1049ab734). The native ruler passes the same scene's sequence
// handle at +0x168 to its marker move. Sm2TiItem Start and Duration getters
// use the two positions at +0x188 and +0x198. Read only verified live owners.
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
    struct Span {Position start,duration;};
    static QUuid sequenceId(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline)return {};
        const auto handle=sceneHandle(view);
        if(!handle)return {};
        using namespace MacNativeActiveTimeline;
        const auto sequence=weakTarget(handle,types->expiredMask);
        if(!sequence || pointerAt(sequence)!=types->slide+types->sequenceVtable)return {};
        return QUuid(reinterpret_cast<QObject *>(sequence)->property("UniqueSequenceId").toString());
    }
    static QGraphicsView *viewForSequence(const QUuid &id) {
        QGraphicsView *only=nullptr;
        int count=0;
        for(auto *widget:QApplication::allWidgets()) {
            if(widget->objectName()!="m_TiTimelineView" || !widget->isVisible())continue;
            auto *view=qobject_cast<QGraphicsView *>(widget);
            if(!view || !view->scene())continue;
            const auto sequence=sequenceId(view);
            if(!sequence.isNull() && sequence==id)return view;
            ++count;
            only=sequence.isNull()?view:nullptr;
        }
        return count==1?only:nullptr;
    }
    static std::optional<qint64> playhead(QGraphicsView *view) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline)return {};
        const auto handle=sceneHandle(view);
        if(!handle || handle!=MacNativeActiveTimeline::sequenceHandle(*types))return {};
        const auto scene=quintptr(view->scene());
        Position value{};
        if(!MacNativeImageVerification::copyMemory(scene+0x388,&value,sizeof(value)))return {};
        return value.whole();
    }
    static std::optional<Span> clip(const MacClipColor::Target &target) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline || !target.current())return {};
        Span value{};
        if(!MacNativeImageVerification::copyMemory(quintptr(target.model.data())+0x188,&value,sizeof(value)) ||
           !value.start.whole() || !value.duration.whole())return {};
        return value;
    }
private:
    static std::uintptr_t sceneHandle(QGraphicsView *view) {
        if(!view || !view->scene() || !view->scene()->inherits("UiTiSequenceScene"))return 0;
        return MacNativeActiveTimeline::pointerAt(quintptr(view->scene())+0x168);
    }
    static_assert(sizeof(Position)==16 && sizeof(Span)==32,"Resolve ARM64 frame layout");
};
}
