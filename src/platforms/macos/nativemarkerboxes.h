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
    std::function<void(MarkerAnchor)> edit;
    std::function<void(MarkerAnchor,const MarkerText &,const MarkerText &)> commit;
    void bind(const QPointer<QObject> &owner) {sequence=owner;}
    NativeEditMarkerText source() const {return NativeEditMarkerText(sequence);}
    bool hasSequence() const {return !sequence.isNull();}
    explicit NativeMarkerBoxes(QString fieldsPath=settingsProfilePath("MarkerBoxFields.json"))
        :NativeMarkerBoxes(std::make_shared<MarkerBoxFields>(std::move(fieldsPath))) {}
    explicit NativeMarkerBoxes(std::shared_ptr<MarkerBoxFields> fields)
        :session(std::move(fields)) {
        session.edit=[this](MarkerAnchor anchor){if(edit)edit(anchor);};
        session.commit=[this](MarkerAnchor anchor,const MarkerText &before,const MarkerText &next){
            if(commit)commit(anchor,before,next);
        };
    }
    bool contains(const MarkerAnchor &anchor) const {
        return anchor.clip.isEmpty() && anchor.timeline==session.timeline() && session.contains(anchor.frame);
    }
    void timestamp(const MarkerAnchor &anchor,const QString &time) {
        if(anchor.clip.isEmpty() && anchor.timeline==session.timeline() && !time.isEmpty())observed[anchor.frame]=time;
    }
    void timing(const MarkerAnchor &anchor,const QStringList &values) {
        if(values.size()!=2 || !contains(anchor))return;
        timestamp(anchor,values.first());
        durations[anchor.frame]=values.last();
    }
    void occlusion(const MarkerPresentation &current) {
        session.occlusion(current.playhead,current.clips,current.scrollbars);
    }
    void previewText(MarkerPresentation &frame) const {
        if(session.empty())return;
        for(auto &marker:frame.markers) {
            if(!contains(marker.anchor))continue;
            const auto *box=session.boxAt(marker.anchor.frame);
            if(!box || !box->draft())continue;
            marker.text.name=box->text().name;
            marker.text.notes=box->text().notes;
        }
    }
    bool active() const {return !session.empty() || !session.savedFrames().isEmpty();}
    void suspend(const QString &timeline) {
        if(timeline!=session.timeline())switchTimeline(timeline);
        session.suspend();
    }
    void rebind(const RulerMarkerChanges &change,const MarkerBoxLayoutStore::Layouts &restored) {
        session.rebind(change,restored);
        auto times=observed;
        auto lengths=durations;
        for(auto frame:change.removed) {
            times.remove(frame);
            lengths.remove(frame);
        }
        for(auto from:change.moves.keys()) {
            times.remove(from);
            lengths.remove(from);
        }
        const auto rate=observed.isEmpty()?0:NativeEditMarkerText(sequence).nominalRate();
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it) {
            const auto from=it.key(),to=it.value();
            const auto time=observed.value(from);
            if(const auto clock=MarkerTimecode::parse(time,rate))
                times[to]=clock->format(*clock->count(time)+to-from);
            if(durations.contains(from))lengths[to]=durations.value(from);
        }
        observed=std::move(times);
        durations=std::move(lengths);
        rows.clear();
        numbers.clear();
    }
    void present(MarkerPaintLayer &layer,const QString &timeline,const MarkerFrameAxis &axis,bool moving,int dragOffset=0) {
        if(session.timeline()!=timeline)switchTimeline(timeline);
        QSet<qint64> selected;
        QHash<qint64,int> widths;
        QHash<qint64,qint64> destinations;
        if(active())for(const auto &marker:layer.current().markers) {
            if(!marker.anchor.clip.isEmpty())continue;
            const auto frame=marker.paintSource.value_or(marker.anchor).frame;
            if(marker.paintSource && marker.paintSource->clip.isEmpty() && marker.paintSource->timeline==timeline &&
               frame!=marker.anchor.frame)destinations.insert(frame,marker.anchor.frame);
            if(dragOffset && marker.selected)selected.insert(frame);
            widths.insert(frame,displayWidth(marker));
        }
        session.present(layer.parentWidget(),timeline,layer.current().tracks,axis,selected,dragOffset,widths,destinations);
        if(!active())return;
        const NativeEditMarkerText source(sequence);
        if(!moving && source.available()) {
            for(auto frame:session.savedFrames()) {
                if(session.suppressedFrame(frame) || !source.atFrame(frame))continue;
                open(layer,{timeline,{},frame},{});
            }
        }
        occlusion(layer.current());
        if(moving || !destinations.isEmpty())return;
        for(auto frame:session.frames()) {
            if(session.suppressedFrame(frame))continue;
            const auto marker=read(layer,frame,source);
            if(!marker)continue;
            session.update(frame,content(*marker,source.nominalRate()),layer.accent(*marker));
            session.setPaint(frame,layer.boxPaint(*marker));
        }
    }
    void manager(QMenu &menu) {session.addManager(menu);}
    MarkerBoxSession &placement() {return session;}
    void promote(MarkerPaintLayer &layer,const MarkerProjection &marker,MarkerBox *box) {
        if(!open(layer,marker.anchor,{},marker.text.time,box)) {
            box->hide();
            box->deleteLater();
        }
    }
    void rulerMenu(QMenu &menu,MarkerPaintLayer &layer,const MarkerProjection &marker) {
        if(!marker.anchor.clip.isEmpty())return;
        timestamp(marker.anchor,marker.text.time);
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
                const auto source=NativeEditMarkerText(sequence).rulerMarkers();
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
        if(!rate && !result.text.time.isEmpty()) {
            for(int candidate:{24,25,30,48,50,60,100,120}) {
                const auto clock=MarkerTimecode::parse(result.text.time,candidate);
                if(!clock || clock->count(result.text.time)!=marker.anchor.frame)continue;
                if(rate){rate=0;break;}
                rate=candidate;
            }
        }
        if(result.columns.value("End TC").isEmpty())result.columns["End TC"]=marker.endTime;
        if(marker.frameCount>1) {
            if(rate)result.columns["Duration"]=MarkerTimecode{rate,false}.format(marker.frameCount);
            if(const auto clock=MarkerTimecode::parse(result.text.time,rate)) {
                result.columns["End TC"]=clock->end(result.text.time,marker.frameCount);
            }
        }
        if(result.columns.value("Color").isEmpty())result.columns["Color"]=marker.native;
        return result;
    }
private:
    struct Pending {MarkerAnchor anchor;QPersistentModelIndex row;};
    Pending pending;
    QElapsedTimer age;
    MarkerBoxSession session;
    QPointer<QObject> sequence;
    QHash<qint64,QPersistentModelIndex> rows;
    QHash<qint64,QString> observed;
    QHash<qint64,QString> durations;
    QHash<qint64,int> numbers;
    void switchTimeline(const QString &timeline) {
        pending={};
        rows.clear();
        observed.clear();
        durations.clear();
        numbers.clear();
        session.clear();
        session.present(nullptr,timeline,{},{});
    }
    MarkerBoxContent content(const MarkerProjection &marker,int rate) {
        auto data=columns(rows.value(marker.anchor.frame));
        if(data.value("Name")!=marker.text.name ||
           (!marker.text.time.isEmpty() && data.value("Start TC")!=marker.text.time))data.clear();
        if(!marker.text.time.isEmpty())observed[marker.anchor.frame]=marker.text.time;
        if(data.value("Start TC").isEmpty())data["Start TC"]=observed.value(marker.anchor.frame);
        if(data.value("Duration").isEmpty())data["Duration"]=durations.value(marker.anchor.frame);
        if(data.value("Marker Number").isEmpty() && numbers.contains(marker.anchor.frame))
            data["Marker Number"]=QString::number(numbers.value(marker.anchor.frame));
        return fields(marker,rate,std::move(data));
    }
    // Query the Index only on explicit open. A timeline can have multiple
    // markers with identical names, and other Index tabs also expose Start TC.
    void bindIndex(const MarkerProjection &marker,const NativeEditMarkerText &source) {
        const auto records=source.rulerMarkers();
        int number=1;
        int matches=0;
        for(const auto &record:records) {
            if(record.frame<marker.anchor.frame)++number;
            if(record.text.name==marker.text.name && record.text.notes==marker.text.notes)++matches;
        }
        if(!records.isEmpty())numbers[marker.anchor.frame]=number;
        if(matches!=1 || rows.contains(marker.anchor.frame))return;
        auto *main=resolveMainWindow();
        auto *index=main?main->findChild<QWidget *>("frameEditPageEditIndex"):nullptr;
        if(!index)return;
        QPersistentModelIndex found;
        for(auto *view:index->findChildren<QAbstractItemView *>()) {
            const auto *model=view->model();
            if(!model || model->rowCount()>4096)continue;
            const auto headers=columns(model->index(0,0));
            if(!headers.contains("Start TC") || !headers.contains("Name") ||
               (!headers.contains("Marker Number") && !headers.contains("Notes")))continue;
            for(int i=0;i<model->rowCount();++i) {
                const auto row=model->index(i,0);
                const auto data=columns(row);
                if(data.value("Name")!=marker.text.name || data.value("Notes")!=marker.text.notes ||
                   data.value("Start TC").isEmpty())continue;
                if(found.isValid())return;
                found=row;
            }
        }
        if(found.isValid())rows.insert(marker.anchor.frame,found);
    }
    std::optional<MarkerProjection> read(MarkerPaintLayer &layer,qint64 frame,const NativeEditMarkerText &source) {
        for(const auto &marker:layer.current().markers)
            if(marker.anchor.clip.isEmpty() && marker.anchor.frame==frame)return marker;
        const auto record=source.atFrame(frame);
        if(!record)return {};
        MarkerProjection marker{{session.timeline(),{},frame},{},record->color};
        marker.text=record->text;
        marker.frameCount=record->duration;
        return marker;
    }
    static int displayWidth(const MarkerProjection &marker) {
        return qMax(1,qRound(marker.duration.width()));
    }
    MarkerBox *open(MarkerPaintLayer &layer,const MarkerAnchor &anchor,const QPersistentModelIndex &row,
                    const QString &time={},MarkerBox *existing=nullptr) {
        if(session.timeline()!=anchor.timeline || !sequence ||
           QUuid(sequence->property("UniqueSequenceId").toString())!=QUuid(anchor.timeline))return nullptr;
        const NativeEditMarkerText source(sequence);
        const auto marker=read(layer,anchor.frame,source);
        if(!marker)return nullptr;
        if(session.empty()) {
            auto *view=qobject_cast<QGraphicsView *>(layer.parentWidget()->parentWidget());
            if(auto *viewport=dynamic_cast<TimelineContentViewport *>(layer.parentWidget()))
                view=viewport->nativeView();
            auto geometry=NativeEditMarkerProjection::rulerAxis(view,layer.current().tracks);
            for(const auto &item:layer.current().markers) {
                if(!item.anchor.clip.isEmpty())continue;
                const auto x=item.duration.isEmpty()?item.head.center().x():item.duration.left();
                geometry.observe(item.anchor.frame,x,item.frameCount,item.duration.width());
            }
            session.setAxis(geometry);
        }
        if(row.isValid())rows.insert(anchor.frame,row);
        if(anchor.timeline==MacNativeMarkerIdentity::timeline())bindIndex(*marker,source);
        if(!time.isEmpty())observed[anchor.frame]=time;
        const auto frame=anchor.frame;
        session.setMarkerWidth(frame,displayWidth(*marker));
        auto *box=session.open(anchor,content(*marker,source.nominalRate()),layer.accent(*marker),
                               existing?std::optional<QPoint>(existing->mapToGlobal({})):std::nullopt,existing);
        occlusion(layer.current());
        session.setPaint(frame,layer.boxPaint(*marker));
        return box;
    }
    void add(QMenu &menu,MarkerPaintLayer &layer,const MarkerAnchor &anchor,const QPersistentModelIndex &row) {
        for(auto *action:menu.actions())if(action->objectName()=="openGateMarkerBoxAction")return;
        auto *action=menu.addAction(contains(anchor)?"Reveal Marker Box":"Open Marker Box");
        action->setObjectName("openGateMarkerBoxAction");
        connect(action,&QAction::triggered,this,[this,owner=QPointer<MarkerPaintLayer>(&layer),anchor,row]{
            if(!owner || anchor.timeline!=session.timeline())return;
            if(contains(anchor))session.reveal(anchor.frame);
            else open(*owner,anchor,row);
        });
        connect(&menu,&QMenu::aboutToHide,action,&QObject::deleteLater);
    }
};
}
