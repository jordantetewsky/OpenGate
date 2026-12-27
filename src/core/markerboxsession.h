// SPDX-License-Identifier: MIT
#pragma once
#include "markerbox.h"
#include "markerpaintlayer.h"
#include <QPointer>
#include <QHash>
#include <utility>

namespace Unbound {
// Geometry comes from the same presentation as the marker heads. Use an
// actual range or two distinct frames to measure the current zoom.
struct MarkerFrameAxis {
    qint64 origin=0;
    qreal x=0,step=0;
    bool valid=false;
    void observe(qint64 frame,qreal position,int frames=1,qreal width=0) {
        if(!valid) {
            origin=frame;
            x=position;
            valid=true;
        }
        if(frames>1 && width>0)step=width/(frames-1);
        else if(!step && frame!=origin)step=(position-x)/double(frame-origin);
    }
    std::optional<qreal> position(qint64 frame) const {
        if(!valid || (frame!=origin && step<=0))return {};
        return x+(frame-origin)*step;
    }
    std::optional<qint64> frame(qreal position) const {
        if(step<=0 || !std::isfinite(position))return {};
        return origin+qRound64((position-x)/step);
    }
};

class MarkerBoxSession : public QObject {
public:
    using Placement=MarkerBox::Placement;
    std::function<void(MarkerAnchor)> edit;
    std::function<void(MarkerAnchor,const MarkerText &,const MarkerText &)> commit;
    explicit MarkerBoxSession(QString path=settingsProfilePath("MarkerBoxFields.json")):fields(std::move(path)) {}
    ~MarkerBoxSession() override {clear();}
    bool empty() const {return entries.isEmpty();}
    int count() const {return entries.size();}
    QString timeline() const {return sequence;}
    bool contains(qint64 frame) const {return entries.contains(frame);}
    bool dragging() const {
        for(const auto &entry:entries)if(entry.box && entry.box->moving())return true;
        return false;
    }
    void suspend() {
        for(auto &entry:entries)if(entry.box) {
            entry.box->hide();
            if(entry.box->parentWidget())entry.box->setParent(nullptr);
        }
        surface=nullptr;
    }
    void clear() {
        const auto old=std::exchange(entries,{});
        for(const auto &entry:old)if(entry.box)delete entry.box.data();
        sequence.clear();
        surface=nullptr;
    }
    void present(QWidget *parent,const QString &timeline,const QRect &tracks,const MarkerFrameAxis &next) {
        if(sequence!=timeline)clear();
        sequence=timeline;
        surface=parent;
        area=tracks;
        axis=next;
        arrange();
    }
    void setAxis(const MarkerFrameAxis &next){axis=next;}
    MarkerBox *createBox(QWidget *parent) {
        return new MarkerBox(parent,fields);
    }
    void occlusion(const QRegion &cursor,const QRegion &items) {
        if(entries.isEmpty() || (cursor==playhead && items==clips))return;
        playhead=cursor;
        clips=items;
        for(auto &entry:entries)if(entry.onScreen)clip(entry);
    }
    MarkerBox *open(const MarkerAnchor &anchor,const MarkerBoxContent &content,const QColor &accent,
                    std::optional<QPoint> destination={},MarkerBox *existing=nullptr) {
        if(!surface || anchor.timeline!=sequence || !anchor.clip.isEmpty())return nullptr;
        auto &entry=entries[anchor.frame];
        if(!entry.box) {
            entry.box=existing?existing:createBox(surface);
            entry.box->engaged={};
            entry.frame=anchor.frame;
            entry.y=area.top()+8;
            entry.box->place=[this,box=entry.box](Placement mode){place(box,mode);};
            entry.box->dropped=[this,box=entry.box](QPoint global){drop(box,global);};
            entry.box->dismissed=[this,box=entry.box]{close(box);};
            if(commit)entry.box->commit=[this,box=entry.box](const MarkerText &before,const MarkerText &next){
                for(auto it=entries.cbegin();it!=entries.cend();++it)
                    if(it->box==box){commit({sequence,{},it.key()},before,next);return;}
            };
            entry.box->resized=[this]{arrange();};
            entry.box->edit=[this,box=entry.box]{
                if(!edit)return;
                for(auto it=entries.cbegin();it!=entries.cend();++it)
                    if(it->box==box){edit({sequence,{},it.key()});return;}
            };
            entry.box->selectField=[this](QString field,bool checked) {
                if(fields.set(field,checked))
                    for(auto &item:entries)if(item.box)item.box->refreshFields();
            };
        }
        entry.box->showContent(content,accent);
        if(destination)placeAt(entry,surface->mapFromGlobal(*destination));
        if(!existing)arrange();
        entry.box->raise();
        return entry.box;
    }
    void update(qint64 frame,const MarkerBoxContent &content,const QColor &accent) {
        auto it=entries.find(frame);
        if(it!=entries.end() && it->box)it->box->showContent(content,accent);
    }
    void setPaint(qint64 frame,const ColorPreset &paint) {
        auto it=entries.find(frame);
        if(it!=entries.end() && it->box)it->box->setPaint(paint);
    }
    QList<qint64> frames() const {return entries.keys();}
    void remove(qint64 frame) {
        const auto item=entries.take(frame);
        if(item.box) {
            item.box->hide();
            item.box->deleteLater();
        }
        arrange();
    }
    void relocate(const MarkerAnchor &from,const MarkerAnchor &to) {
        if(from.timeline!=sequence || to.timeline!=sequence || !from.clip.isEmpty() ||
           !entries.contains(from.frame) || entries.contains(to.frame))return;
        auto entry=entries.take(from.frame);
        if(!entry.placed)entry.frame=to.frame;
        entries.insert(to.frame,entry);
    }
    void addManager(QMenu &parent) {
        if(empty())return;
        auto *manager=parent.addMenu("Marker Boxes");
        manager->setProperty("unboundOwnMenu",true);
        for(auto it=entries.cbegin();it!=entries.cend();++it) {
            if(!it->box)continue;
            auto *action=manager->addAction(it->box->windowTitle());
            connect(action,&QAction::triggered,this,[box=it->box]{if(box)box->raise();});
        }
        manager->addSeparator();
        connect(manager->addAction("Close All Marker Boxes"),&QAction::triggered,this,[this]{
            for(auto frame:frames())remove(frame);
        });
        connect(&parent,&QMenu::aboutToHide,manager,&QObject::deleteLater);
    }
private:
    struct Entry {
        QPointer<MarkerBox> box;
        Placement mode=Placement::Pinned;
        qint64 frame=0;
        int y=0;
        int x=0;
        bool placed=false;
        bool waitingForScale=false;
        bool onScreen=true;
    };
    MarkerBoxFields fields;
    QString sequence;
    QPointer<QWidget> surface;
    QRect area;
    QRegion playhead,clips;
    MarkerFrameAxis axis;
    QHash<qint64,Entry> entries;
    bool arranging=false;
    void arrange() {
        if(!surface || arranging || entries.isEmpty())return;
        arranging=true;
        auto order=entries.keys();
        std::sort(order.begin(),order.end(),[this](qint64 a,qint64 b){
            if(entries.value(a).placed!=entries.value(b).placed)return entries.value(a).placed;
            return a<b;
        });
        QRegion occupied;
        for(auto frame:order) {
            auto &entry=entries[frame];
            position(entry,occupied);
            if(entry.box && entry.onScreen && entry.mode!=Placement::Floating)
                occupied+=entry.box->geometry().adjusted(-4,-4,4,4);
            if(entry.box && entry.onScreen && entry.box->keepAbove() && entry.mode!=Placement::Floating)
                entry.box->raise();
        }
        arranging=false;
    }
    Entry *find(MarkerBox *box) {
        for(auto &entry:entries)if(entry.box==box)return &entry;
        return nullptr;
    }
    void close(MarkerBox *box) {
        for(auto it=entries.begin();it!=entries.end();++it)
            if(it->box==box){remove(it.key());return;}
    }
    void place(MarkerBox *box,Placement mode) {
        auto *entry=find(box);
        if(!entry || !surface)return;
        const auto local=surface->mapFromGlobal(box->mapToGlobal({}));
        entry->mode=mode;
        placeAt(*entry,local);
        arrange();
        box->raise();
    }
    void placeAt(Entry &entry,QPoint local) {
        entry.placed=true;
        entry.y=qBound(area.top(),local.y(),qMax(area.top(),area.bottom()+1-entry.box->height()));
        entry.x=qBound(area.left(),local.x(),qMax(area.left(),area.right()-24));
        entry.waitingForScale=false;
        if(entry.mode==Placement::Pinned) {
            if(auto frame=axis.frame(entry.x))entry.frame=*frame;
            else entry.waitingForScale=true;
        }
    }
    void drop(MarkerBox *box,QPoint global) {
        auto *entry=find(box);
        if(!entry || !surface || entry->mode==Placement::Floating)return;
        if(entry->mode==Placement::Docked)entry->mode=Placement::Unpinned;
        placeAt(*entry,surface->mapFromGlobal(global));
        arrange();
    }
    void position(Entry &entry,const QRegion &occupied) {
        auto *box=entry.box.data();
        if(!box || !surface || box->moving())return;
        box->attach(surface,entry.mode);
        entry.onScreen=true;
        if(entry.mode==Placement::Pinned) {
            if(entry.waitingForScale) {
                if(auto frame=axis.frame(entry.x)) {
                    entry.frame=*frame;
                    entry.waitingForScale=false;
                }
            }
            const auto x=entry.waitingForScale?std::optional<qreal>(entry.x):axis.position(entry.frame);
            if(!x || *x>area.right() || *x+box->width()<=area.left()) {
                entry.onScreen=false;
                box->hide();
                return;
            }
            QRect at(QPoint(qRound(*x),entry.y),box->size());
            if(!entry.placed && occupied.intersects(at)) {
                const auto band=occupied.intersected(QRect(at.left(),area.top(),at.width(),area.height()));
                const auto below=band.boundingRect().bottom()+1;
                const auto above=band.boundingRect().top()-at.height();
                if(below+at.height()<=area.bottom()+1)at.moveTop(below);
                else if(above>=area.top())at.moveTop(above);
            }
            box->moveTo(at.topLeft());
        } else if(entry.mode==Placement::Unpinned) {
            box->moveTo({entry.x,entry.y});
        } else if(entry.mode==Placement::Docked) {
            box->moveTo({qMax(area.left(),area.right()+1-box->width()),entry.y});
        }
        clip(entry);
    }
    void clip(Entry &entry) {
        auto *box=entry.box.data();
        if(!box || !surface || box->moving() || !entry.onScreen)return;
        QRegion visible(box->geometry());
        if(entry.mode!=Placement::Floating) {
            visible&=area;
            visible-=playhead;
            if(box->behindClips)visible-=clips;
        }
        if(visible.isEmpty()){box->hide();return;}
        visible.translate(-box->pos());
        if(visible==QRegion(box->rect()))visible={};
        if(box->mask()!=visible)box->setMask(visible);
        if(box->isHidden())box->show();
    }
};
}
