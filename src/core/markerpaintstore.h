// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "colorpreset.h"
#include "clipcolorfallback.h"
#include "markercolorcommands.h"
#include "markerline.h"
#include "settingsprofile.h"
#include <QCryptographicHash>
#include <QHash>
#include <QSet>
#include <functional>
#include <memory>
#include "rulermarkerchanges.h"

namespace Unbound {
// A clip marker and a ruler marker can share a frame. Neither color nor
// transient graphics-item addresses identify a document marker.
struct MarkerAnchor {
    QString timeline,clip;
    qint64 frame=0;
    bool valid() const {return !timeline.isEmpty() && timeline.size()<=128 && clip.size()<=128;}
    QString key() const {return clip+":"+QString::number(frame);}
};
struct MarkerPaintRecord {
    ColorPreset paint;
    QString native;
    MarkerLineOverrides line;
    bool verifiedNative=true;
    bool usesNativeHead() const {return paint.id=="resolve-marker-"+native.toLower();}
    bool operator==(const MarkerPaintRecord &other) const {
        return paint==other.paint && native==other.native && line.json()==other.line.json() &&
               verifiedNative==other.verifiedNative;
    }
};
class MarkerPaintStore {
public:
    using Snapshot=std::optional<MarkerPaintRecord>;
    using History=std::function<bool(const MarkerAnchor &,Snapshot,Snapshot,const QString &)>;
    History history;
    explicit MarkerPaintStore(QString directory=settingsProfilePath("MarkerPaint"))
        :directory(std::move(directory)) {}
    void suppressRuler(const QString &timeline,const QSet<qint64> &frames) {
        if(frames.isEmpty())suppressed.remove(timeline);
        else suppressed.insert(timeline,frames);
    }
    bool suppressedRuler(const MarkerAnchor &anchor) const {
        if(!anchor.clip.isEmpty() || suppressed.isEmpty())return false;
        const auto it=suppressed.constFind(anchor.timeline);
        return it!=suppressed.cend() && it->contains(anchor.frame);
    }
    const MarkerPaintRecord *find(const MarkerAnchor &anchor,const QString &native={}) {
        if(suppressedRuler(anchor))return nullptr;
        if(!anchor.valid())return nullptr;
        const auto &rows=load(anchor.timeline).rows;
        const auto it=rows.constFind(anchor.key());
        if(it==rows.cend() || (it->verifiedNative && !native.isEmpty() && it->native!="Unknown" &&
                              it->native!=native))return nullptr;
        return &it.value();
    }
    bool assign(const MarkerAnchor &anchor,const ColorPreset *paint,const QString &native,bool verified=true) {
        if(suppressedRuler(anchor) || !anchor.valid() || (paint && (!paint->opaque() || native.isEmpty())))return false;
        auto &document=load(anchor.timeline);
        if(!document.valid)return false;
        auto next=document.rows;
        const auto key=anchor.key();
        if(!paint) {
            if(!next.remove(key))return true;
        } else {
            const auto previous=next.value(key);
            next[key]={*paint,native,previous.line,verified};
        }
        return save(anchor,document,next);
    }
    bool recolor(const MarkerAnchor &anchor,const ColorPreset &paint,const QString &native,const QString &fallback) {
        if(!anchor.valid() || !paint.opaque())return false;
        const auto *existing=find(anchor,native);
        const auto original=native.isEmpty() && existing?existing->native:native;
        const auto color=original.isEmpty()?fallback:original;
        if(color.isEmpty())return false;
        const MarkerPaintRecord next{paint,color,existing?existing->line:MarkerLineOverrides{},
                                     !native.isEmpty() || (existing && existing->verifiedNative)};
        return edit(anchor,next,"Marker Color");
    }
    bool replace(const MarkerAnchor &anchor,const Snapshot &expected,const Snapshot &next) {
        if(suppressedRuler(anchor))return false;
        if(!anchor.valid() || (next && (!next->paint.opaque() || next->native.isEmpty())))return false;
        auto &document=load(anchor.timeline);
        if(!document.valid || !(snapshot(anchor)==expected))return false;
        auto rows=document.rows;
        if(next)rows[anchor.key()]=*next;
        else rows.remove(anchor.key());
        return save(anchor,document,rows);
    }
    bool relocate(const MarkerAnchor &from,const MarkerAnchor &to) {
        if(!from.valid() || !to.valid() || from.timeline!=to.timeline || from.clip!=to.clip)return false;
        auto &document=load(from.timeline);
        if(!document.valid || !document.rows.contains(from.key()))return false;
        if(from.key()==to.key())return true;
        if(document.rows.contains(to.key()))return false;
        auto next=document.rows;
        const auto paint=next.take(from.key());
        next.insert(to.key(),paint);
        return save(to,document,next);
    }
    bool relocateRuler(const QString &timeline,const QSet<qint64> &frames,qint64 delta) {
        if(timeline.isEmpty() || frames.isEmpty() || !delta || delta<INT32_MIN || delta>INT32_MAX)return false;
        RulerMarkerChanges change;
        for(auto frame:frames) {
            if(frame<0 || frame>INT32_MAX || frame+delta<0 || frame+delta>INT32_MAX)return false;
            change.moves.insert(frame,frame+delta);
        }
        return rebindRuler(timeline,change,{});
    }
    using Restored=QHash<qint64,MarkerPaintRecord>;
    bool rebindRuler(const QString &timeline,const RulerMarkerChanges &change,const Restored &restored,
                     const RulerMarkerChanges::Snapshot *after=nullptr) {
        auto &document=load(timeline);
        if(!document.valid)return false;
        auto next=document.rows;
        Rows moved;
        const auto key=[&](qint64 frame){return MarkerAnchor{timeline,{},frame}.key();};
        for(auto frame:change.removed)next.remove(key(frame));
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it) {
            const auto from=key(it.key()),to=key(it.value());
            if(next.contains(from))moved.insert(to,next.take(from));
        }
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it)
            if(next.contains(key(it.value())))return false;
        for(auto it=restored.cbegin();it!=restored.cend();++it)moved.insert(key(it.key()),it.value());
        for(auto it=moved.cbegin();it!=moved.cend();++it) {
            if(next.contains(it.key()))return false;
            next.insert(it.key(),it.value());
        }
        if(after) {
            const auto updateNative=[&](qint64 frame) {
                auto paint=next.find(key(frame));
                const auto marker=after->constFind(frame);
                if(paint==next.end() || marker==after->cend() || marker->color.isEmpty())return;
                if(!paint->usesNativeHead())paint->native=marker->color;
            };
            for(auto frame:change.moves)updateNative(frame);
            for(auto frame:change.resized)updateNative(frame);
        }
        if(next!=document.rows && !save({timeline,{},0},document,next))return false;
        auto &bindings=historyAnchors[timeline];
        QHash<qint64,std::weak_ptr<MarkerAnchor>> shifted;
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it) {
            if(auto anchor=bindings.take(it.key()).lock()) {
                anchor->frame=it.value();
                shifted.insert(it.value(),anchor);
            }
        }
        for(auto it=shifted.cbegin();it!=shifted.cend();++it)bindings.insert(it.key(),it.value());
        return true;
    }
    std::shared_ptr<MarkerAnchor> historyAnchor(const MarkerAnchor &anchor) {
        if(!anchor.clip.isEmpty())return std::make_shared<MarkerAnchor>(anchor);
        auto &reference=historyAnchors[anchor.timeline][anchor.frame];
        if(auto existing=reference.lock())return existing;
        auto result=std::make_shared<MarkerAnchor>(anchor);
        reference=result;
        return result;
    }
    bool overrideLine(const MarkerAnchor &anchor,const MarkerLineOverrides &value,const QString &native={}) {
        const auto *record=find(anchor);
        if((!record && native.isEmpty()) || !anchor.clip.isEmpty() || !MarkerLineOverrides::read(value.json()))return false;
        MarkerPaintRecord next=record?*record:MarkerPaintRecord{
            MarkerColorCommands::reference(native).value_or(MarkerColorCommands::unknown()),native,{}};
        next.line=value;
        return edit(anchor,next,"Marker Line");
    }
    bool empty(const QString &timeline) {return timeline.isEmpty() || load(timeline).rows.isEmpty();}
    QVector<MarkerAnchor> anchors(const QString &timeline) {
        QVector<MarkerAnchor> result;
        const auto &rows=load(timeline).rows;
        for(auto it=rows.cbegin();it!=rows.cend();++it) {
            const int split=it.key().lastIndexOf(':');
            bool valid=false;
            const auto frame=it.key().mid(split+1).toLongLong(&valid);
            if(split>=0 && valid)result.append({timeline,it.key().left(split),frame});
        }
        return result;
    }
    std::function<void(const MarkerAnchor &)> changed;
    std::function<void()> previewChanged;
    void previewOpacity(const MarkerAnchor &anchor,std::optional<int> value) {
        previewAnchor=anchor;
        opacity=value;
        if(previewChanged)previewChanged();
    }
    std::optional<int> previewOpacity(const MarkerAnchor &anchor) const {
        if(opacity && anchor.timeline==previewAnchor.timeline && anchor.key()==previewAnchor.key())return opacity;
        return {};
    }
private:
    Snapshot snapshot(const MarkerAnchor &anchor) {
        const auto *record=find(anchor);
        if(record)return *record;
        return {};
    }
    bool edit(const MarkerAnchor &anchor,const MarkerPaintRecord &next,const QString &label) {
        const auto before=snapshot(anchor);
        if(before && *before==next)return true;
        if(history)return history(anchor,before,next,label);
        return replace(anchor,before,next);
    }
    MarkerAnchor previewAnchor;
    std::optional<int> opacity;
    QHash<QString,QHash<qint64,std::weak_ptr<MarkerAnchor>>> historyAnchors;
    using Rows=QHash<QString,MarkerPaintRecord>;
    struct Document {Rows rows;bool valid=true;};
    QString directory;
    QHash<QString,Document> documents;
    QHash<QString,QSet<qint64>> suppressed;
    QString path(const QString &timeline) const {
        return directory+"/"+QCryptographicHash::hash(timeline.toUtf8(),QCryptographicHash::Sha256).toHex()+".json";
    }
    Document &load(const QString &timeline) {
        if(documents.contains(timeline))return documents[timeline];
        auto &document=documents[timeline];
        QFile file(path(timeline));
        if(!file.exists())return document;
        document.valid=false;
        if(!file.open(QIODevice::ReadOnly) || file.size()>8*1024*1024)return document;
        const auto root=QJsonDocument::fromJson(file.readAll()).object();
        if(root["version"].toInt()!=1 || root["timeline"].toString()!=timeline || !root["markers"].isObject())return document;
        const auto rows=root["markers"].toObject();
        Rows decoded;
        for(auto it=rows.begin();it!=rows.end();++it) {
            const auto value=it.value().toObject();
            MarkerPaintRecord row;
            QString error;
            const auto line=MarkerLineOverrides::read(value["line"].toObject());
            row.native=value["native"].toString();
            if(!line || row.native.isEmpty() || !ColorPreset::parse(value["paint"].toObject(),row.paint,error)
               || !row.paint.opaque())return document;
            row.line=*line;
            // Older editors stored a nearest-color guess as if it had been
            // observed. A verified native color still protects reused frames.
            row.verifiedNative=value.contains("verifiedNative")?value["verifiedNative"].toBool(true):
                row.usesNativeHead() || row.native!=ClipColorFallback::nearest(row.paint,MarkerColorCommands::stock());
            decoded.insert(it.key(),row);
        }
        document.rows=std::move(decoded);
        document.valid=true;
        return document;
    }
    bool save(const MarkerAnchor &anchor,Document &document,const Rows &rows) {
        const auto &timeline=anchor.timeline;
        QJsonObject data;
        for(auto it=rows.cbegin();it!=rows.cend();++it)
            data[it.key()]=QJsonObject{{"paint",it->paint.json()},{"native",it->native},{"line",it->line.json()},
                                       {"verifiedNative",it->verifiedNative}};
        if(!QDir().mkpath(directory) || !AtomicJsonFile::write(path(timeline),
            {{"version",1},{"timeline",timeline},{"markers",data}}))return false;
        document.rows=rows;
        if(changed)changed(anchor);
        return true;
    }
};
}
