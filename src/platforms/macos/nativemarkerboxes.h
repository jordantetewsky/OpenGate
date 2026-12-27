// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkerprojection.h"
#include <QAbstractItemView>
#include <QPersistentModelIndex>
#include <QElapsedTimer>

namespace Unbound {
// Resolve supplies the marker and its identity. Keep the index binding only
// while the source row is valid, and never match duplicate names by row order.
class NativeMarkerBoxes : public QObject {
public:
    bool active() const {return !session.empty();}
    void suspend(const QString &timeline) {
        if(timeline!=session.timeline())switchTimeline(timeline);
        session.suspend();
    }
    void relocated(const MarkerAnchor &from,const MarkerAnchor &to) {
        session.relocate(from,to);
        rows.remove(from.frame);
    }
    void present(MarkerPaintLayer &layer,const QString &timeline,const MarkerFrameAxis &axis,bool moving) {
        if(session.timeline()!=timeline)switchTimeline(timeline);
        session.present(layer.parentWidget(),timeline,layer.current().tracks,axis);
        if(session.empty() || moving)return;
        const NativeEditMarkerText source;
        for(auto frame:session.frames()) {
            const auto marker=read(layer,frame,source);
            if(!marker) {
                if(source.available()) {
                    session.remove(frame);
                    rows.remove(frame);
                }
                continue;
            }
            session.update(frame,content(*marker,source.nominalRate()),layer.accent(*marker));
        }
    }
    void manager(QMenu &menu) {session.addManager(menu);}
    void rulerMenu(QMenu &menu,MarkerPaintLayer &layer,const MarkerProjection &marker) {
        if(!marker.anchor.clip.isEmpty())return;
        add(menu,layer,marker.anchor,{});
    }
    void indexClick(QWidget *origin,const QPoint &global,MarkerPaintLayer &layer) {
        pending={};
        for(auto *parent=origin;parent;parent=parent->parentWidget()) {
            auto *view=qobject_cast<QAbstractItemView *>(parent);
            if(!view)continue;
            const auto row=view->indexAt(view->viewport()->mapFromGlobal(global));
            if(!row.isValid())return;
            const auto data=columns(row);
            if(!data.contains("Start TC") || !data.contains("Name"))return;
            auto anchor=resolve(data,layer.current(),session.timeline());
            if(!anchor) {
                MarkerPresentation all;
                const auto source=NativeEditMarkerText{}.rulerMarkers();
                for(const auto &record:source) {
                    MarkerProjection marker{{session.timeline(),{},record.frame},{},record.color};
                    marker.text=record.text;
                    all.markers.append(marker);
                }
                anchor=resolve(data,all,session.timeline());
            }
            if(!anchor)return;
            pending={*anchor,row};
            age.start();
            return;
        }
    }
    bool indexMenu(QMenu &menu,MarkerPaintLayer &layer) {
        if(!pending.row.isValid() || !age.isValid() || age.elapsed()>500 ||
           pending.anchor.timeline!=session.timeline())return false;
        add(menu,layer,pending.anchor,pending.row);
        pending={};
        return true;
    }
    static QMap<QString,QString> columns(const QModelIndex &row) {
        QMap<QString,QString> result;
        if(!row.isValid())return result;
        const auto *model=row.model();
        const int count=qMin(64,model->columnCount(row.parent()));
        for(int i=0;i<count;++i) {
            auto label=model->headerData(i,Qt::Horizontal).toString().trimmed();
            if(label=="#")label="Marker Number";
            if(label=="Start Timecode")label="Start TC";
            if(label=="End Timecode")label="End TC";
            if(label.isEmpty() || label=="Frame")continue;
            result[label]=row.sibling(row.row(),i).data().toString();
        }
        return result;
    }
    static std::optional<MarkerAnchor> resolve(const QMap<QString,QString> &data,
                                               const MarkerPresentation &presentation,const QString &timeline) {
        const auto start=data.value("Start TC");
        if(start.isEmpty() || timeline.isEmpty())return {};
        const auto name=data.value("Name");
        const auto notes=data.value("Notes");
        std::optional<MarkerAnchor> found;
        for(const auto &marker:presentation.markers) {
            if(!marker.anchor.clip.isEmpty() || marker.anchor.timeline!=timeline ||
               (!marker.text.time.isEmpty() && marker.text.time!=start) || marker.text.name!=name ||
               (!notes.isEmpty() && marker.text.notes!=notes))continue;
            if(found)return {};
            found=marker.anchor;
        }
        return found;
    }
    static MarkerBoxContent fields(const MarkerProjection &marker,int rate,QMap<QString,QString> data={}) {
        MarkerBoxContent result{marker.text,std::move(data)};
        if(result.text.time.isEmpty())result.text.time=result.columns.value("Start TC");
        if(result.text.time.isEmpty())result.text.time="Frame "+QString::number(marker.anchor.frame);
        if(result.columns.value("End TC").isEmpty())result.columns["End TC"]=marker.endTime;
        if(marker.frameCount>1) {
            if(const auto clock=MarkerTimecode::parse(result.text.time,rate)) {
                result.columns["End TC"]=clock->end(result.text.time,marker.frameCount);
                result.columns["Duration"]=MarkerTimecode{rate,false}.format(marker.frameCount);
            } else if(result.columns.value("End TC").isEmpty())
                result.columns["End TC"]="Frame "+QString::number(marker.anchor.frame+marker.frameCount);
        }
        if(result.columns.value("Color").isEmpty())result.columns["Color"]=marker.native;
        return result;
    }
private:
    struct Pending {MarkerAnchor anchor;QPersistentModelIndex row;};
    Pending pending;
    QElapsedTimer age;
    MarkerBoxSession session;
    QHash<qint64,QPersistentModelIndex> rows;
    void switchTimeline(const QString &timeline) {
        pending={};
        rows.clear();
        session.clear();
        session.present(nullptr,timeline,{},{});
    }
    MarkerBoxContent content(const MarkerProjection &marker,int rate) {
        auto data=columns(rows.value(marker.anchor.frame));
        if(data.value("Name")!=marker.text.name ||
           (!marker.text.time.isEmpty() && data.value("Start TC")!=marker.text.time))data.clear();
        return fields(marker,rate,std::move(data));
    }
    static std::optional<MarkerProjection> read(MarkerPaintLayer &layer,qint64 frame,const NativeEditMarkerText &source) {
        for(const auto &marker:layer.current().markers)
            if(marker.anchor.clip.isEmpty() && marker.anchor.frame==frame)return marker;
        const auto record=source.atFrame(frame);
        if(!record)return {};
        MarkerProjection marker{{MacNativeMarkerIdentity::timeline(),{},frame},{},record->color};
        marker.text=record->text;
        marker.frameCount=record->duration;
        return marker;
    }
    void add(QMenu &menu,MarkerPaintLayer &layer,const MarkerAnchor &anchor,const QPersistentModelIndex &row) {
        for(auto *action:menu.actions())if(action->objectName()=="openGateMarkerBoxAction")return;
        auto *action=menu.addAction("Open Marker Box");
        action->setObjectName("openGateMarkerBoxAction");
        connect(action,&QAction::triggered,this,[this,owner=QPointer<MarkerPaintLayer>(&layer),anchor,row]{
            if(!owner || session.timeline()!=anchor.timeline || MacNativeMarkerIdentity::timeline()!=anchor.timeline)return;
            const NativeEditMarkerText source;
            const auto marker=read(*owner,anchor.frame,source);
            if(!marker)return;
            if(session.empty()) {
                MarkerFrameAxis geometry;
                for(const auto &item:owner->current().markers) {
                    if(!item.anchor.clip.isEmpty())continue;
                    const auto x=item.duration.isEmpty()?item.head.center().x():item.duration.left();
                    geometry.observe(item.anchor.frame,x,item.frameCount,item.duration.width());
                }
                session.setAxis(geometry);
            }
            if(row.isValid())rows.insert(anchor.frame,row);
            session.open(anchor,content(*marker,source.nominalRate()),owner->accent(*marker));
        });
        connect(&menu,&QMenu::aboutToHide,action,&QObject::deleteLater);
    }
};
}
