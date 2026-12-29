// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkeridentity.h"
#include "../../core/markertext.h"
#include "../../core/rulermarkerchanges.h"
#include "../../core/markertimecode.h"
#include <cmath>
#include <QCryptographicHash>

namespace Unbound {
// Resolve builds its ruler tooltip and marker range from the sequence's marker map.
// The graphics item only carries the time and the pixmap name. Follow the
// same lookup read-only, with the verified sequence and blob types. Other
// images can still supply the text through their native hover popup.
class NativeEditMarkerText {
    struct Position {qint32 frame;double fraction;};
public:
    struct RulerMarker {
        qint64 frame=0;
        int duration=1;
        MarkerText text;
        QString color{};
    };
    NativeEditMarkerText():NativeEditMarkerText(MacNativeActiveTimeline::sequence()) {}
    explicit NativeEditMarkerText(QPointer<QObject> sequence) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        const auto table=types?blobTable(types->layout):0;
        copiedFields=types && types->layout==MacNativeColorDocumentTypes::Layout::Baseline;
        if(!table)return;
        if(!sequence)return;
        for(const auto name:{"FrameRate","TimelineFrameRate","frameRate"}) {
            rate=MarkerTimecode::nominal(sequence->property(name).toDouble());
            if(rate)break;
        }
        const auto blob=MacNativeActiveTimeline::weakTarget(pointer(std::uintptr_t(sequence.data())+0x158));
        if(!blob || pointer(blob)!=types->slide+table)return;
        const auto map=pointer(blob+0x250);
        if(map)availableMap=copy(map+0x10,root);
    }
    int nominalRate() const {return rate;}
    bool available() const {return availableMap;}
    std::optional<QSet<qint64>> rulerFrames() const {
        if(!availableMap)return {};
        QSet<qint64> result;
        if(!visit([&](Position key,std::uintptr_t){
            if(key.fraction!=0 || result.contains(key.frame))return false;
            result.insert(key.frame);
            return true;
        }))return {};
        return result;
    }
    RulerMarker read(QGraphicsObject &item) const {
        if(!root)return {};
        Position key{};
        if(!copy(std::uintptr_t(&item)+0x60,key) || !std::isfinite(key.fraction))return {};
        return lookup(key).value_or(RulerMarker{});
    }
    std::optional<RulerMarker> atFrame(qint64 frame) const {
        if(frame<INT32_MIN || frame>INT32_MAX)return {};
        return lookup({qint32(frame),0});
    }
private:
    std::optional<RulerMarker> lookup(Position key) const {
        auto node=root;
        for(int depth=0;node && depth<48;++depth) {
            Position at{};
            if(!copy(node+0x18,at) || !std::isfinite(at.fraction))return {};
            if(key.frame==at.frame && key.fraction==at.fraction)
                return fields(pointer(node+0x28));
            const bool left=key.frame<at.frame || (key.frame==at.frame && key.fraction<at.fraction);
            node=pointer(node+(left?0x8:0x10));
        }
        return {};
    }
public:
    std::optional<RulerMarkerChanges::Snapshot> snapshot() const {
        if(!availableMap)return {};
        RulerMarkerChanges::Snapshot result;
        if(!visit([&](Position key,std::uintptr_t marker){
            if(key.fraction!=0 || key.frame<0 || result.contains(key.frame) || !marker)return false;
            const auto record=fields(marker);
            if(record.color.isEmpty() && !pointer(marker+0x18))return false;
            result.insert(key.frame,identity(marker,record,copiedFields));
            return true;
        }))return {};
        return result;
    }
    QVector<RulerMarker> rulerMarkers() const {
        QVector<RulerMarker> markers;
        if(!visit([&](Position key,std::uintptr_t marker){
            auto record=fields(marker);
            record.frame=key.frame;
            markers.append(std::move(record));
            return true;
        }))return {};
        return markers;
    }
private:
    template<class Visitor> bool visit(Visitor accept) const {
        QVector<std::uintptr_t> stack;
        if(root)stack.append(root);
        int count=0;
        while(!stack.isEmpty()) {
            if(++count>65536 || stack.size()>64)return false;
            const auto node=stack.takeLast();
            Position key{};
            if(!copy(node+0x18,key) || !std::isfinite(key.fraction) || !accept(key,pointer(node+0x28)))return false;
            if(const auto left=pointer(node+0x8))stack.append(left);
            if(const auto right=pointer(node+0x10))stack.append(right);
        }
        return true;
    }
public:
    static RulerMarkerChanges::Marker identity(std::uintptr_t marker,const RulerMarker &record,bool copiedFields) {
        const auto payload=pointer(marker+0x18);
        RulerMarkerChanges::Marker result{record.text.name,record.text.notes,record.color,record.duration,payload};
        // Studio 21.1.1 ARM64 copies this independent string in the tag
        // assignment routine. It may be empty or shared. Never write it,
        // persist its contents or assume it is a UUID.
        if(payload && copiedFields) {
            const auto field=string(payload+0x98);
            if(!field.isEmpty())result.payloadKey=QCryptographicHash::hash(field.toUtf8(),QCryptographicHash::Sha256);
        }
        return result;
    }
    static RulerMarker fields(std::uintptr_t marker) {
        if(!marker || !pointer(marker+0x20))return {};
        // Resolve 21.1.1's ruler reads the tag payload at +0x18, then
        // parses the second list entry as a decimal frame count.
        const auto payload=pointer(marker+0x18);
        if(!payload)return {};
        const auto color=MacNativeMarkerIdentity::pixmapColor(string(payload));
        const auto list=pointer(payload+0x60);
        if(!list || list>64)return {0,1,{},color};
        const auto first=pointer(payload+0x58);
        if(!first)return {0,1,{},color};
        const auto note=string(first+0x10);
        const auto second=list>=2?pointer(first+8):0;
        const auto third=second && list>=3?pointer(second+8):0;
        bool valid=false;
        const int frames=second?string(second+0x10).toInt(&valid):1;
        return {0,valid && frames>0?frames:1,{{},third?string(third+0x10):QString{},note},
                color};
    }
private:
    // Verified Sm2SequenceLockableBlob tables for the images sharing the
    // same marker lookup, field access and bounded string layout.
    static std::uintptr_t blobTable(MacNativeColorDocumentTypes::Layout layout) {
        using Layout=MacNativeColorDocumentTypes::Layout;
        switch(layout) {
        case Layout::Baseline:return 0x11d2cf690;
        case Layout::Studio2122:return 0x11d3e98c8;
        case Layout::Studio2121:return 0x11d3b58a8;
        case Layout::Studio2120:return 0x11d3b35e8;
        case Layout::Studio2104:return 0x11b56aa20;
        case Layout::Studio2100:return 0x11b552b68;
        case Layout::Beta21:return 0x11b3e6340;
        case Layout::Studio20:return 0;
        }
        return 0;
    }
    bool availableMap=false,copiedFields=false;
    int rate=0;
    std::uintptr_t root=0;
    static std::uintptr_t pointer(std::uintptr_t address) {
        return MacNativeActiveTimeline::pointerAt(address);
    }
    template<class T> static bool copy(std::uintptr_t address,T &value) {
        return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
    }
    static QString string(std::uintptr_t address) {
        quint32 size=0;
        if(!copy(address+0x2c,size) || !size || size>65536)return {};
        const auto data=pointer(address);
        if(!data)return {};
        QByteArray bytes(int(size),Qt::Uninitialized);
        if(!MacNativeImageVerification::copyMemory(data,bytes.data(),size))return {};
        const auto result=QString::fromUtf8(bytes);
        return result.contains(QChar::Null) || result.toUtf8()!=bytes?QString{}:result;
    }
};
}
