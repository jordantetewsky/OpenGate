// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "droppolicy.h"
#include "settingsprofile.h"
#include "timelinepanefloats.h"
#include <QJsonArray>
#include <QSet>
#include <QHash>
#include <QPointer>
#include <QScopedValueRollback>
#include <QSplitter>
#include <QTimer>
#include <QUuid>
#include <functional>

namespace Unbound {
// The native splitter owns membership and each view owns its scene.
// Saved arrangements are keyed by project and verified sequence identities.
class TimelineStackLayout : public QObject {
public:
    using Identity=std::function<QUuid(QWidget *)>;
    std::function<bool(QWidget *)> empty;
    explicit TimelineStackLayout(Identity identify,QString directory=settingsProfilePath("TimelineStacks"))
        :identify(std::move(identify)),directory(std::move(directory)) {
        saveTimer.setSingleShot(true);
        connect(&saveTimer,&QTimer::timeout,this,[this]{flush();});
        floats.changed=[this]{if(!transferring)remember();};
    }
    ~TimelineStackLayout() override {
        flush();
        floats.changed={};
    }
    void attach(QSplitter *next,QUuid project) {
        if(next==splitter && project==active)return;
        flush();
        suspendFloats();
        if(splitter)disconnect(splitter,nullptr,this,nullptr);
        splitter=next;
        active=project;
        saved={};
        waiting=false;
        if(!splitter || active.isNull())return;
        QFile file(path());
        if(file.open(QIODevice::ReadOnly) && file.size()<65536) {
            const auto data=QJsonDocument::fromJson(file.readAll()).object();
            if(data["version"].toInt()==1)saved=data;
        }
        connect(splitter,&QSplitter::splitterMoved,this,[this]{remember();});
        const auto views=saved["views"].toArray();
        waiting=(views.size()>1 || (!views.isEmpty() && views.first().toObject().contains("window"))) && !restore();
    }
    QSplitter *owner() const {return splitter;}
    QUuid project() const {return active;}
    QWidget *paneAt(int index) const {return splitter?floats.pane(splitter->widget(index)):nullptr;}
    int indexOf(QWidget *pane) const {return splitter?splitter->indexOf(floats.slot(pane)):-1;}
    bool floating(QWidget *pane) const {return floats.slot(pane)!=pane;}
    bool hasFloats() const {return floats.active();}
    bool canDetach(QWidget *pane) const {
        if(!splitter || !pane || indexOf(pane)<0 || !pane->isVisible())return false;
        if(floating(pane))return true;
        for(int i=0;i<splitter->count();++i) {
            auto *other=splitter->widget(i);
            if(other!=pane && other->isVisible() && !floating(paneAt(i)))return true;
        }
        return false;
    }
    bool detach(QWidget *pane,QPoint at) {
        if(!canDetach(pane))return false;
        const auto size=pane->size().expandedTo(QSize(420,260));
        return floats.detach(splitter,pane,QRect(at-QPoint(60,16),size));
    }
    bool dock(QWidget *pane) {return floats.dock(pane);}
    void dockAll() {
        if(!floats.active())return;
        suspendFloats();
        remember();
    }
    void suspendFloats() {
        if(!floats.active())return;
        QScopedValueRollback<bool> guard(transferring,true);
        floats.restoreAll();
        if(splitter && !saved.isEmpty())waiting=true;
    }
    void abandonForQuit() {
        flush();
        floats.abandonForQuit();
    }
    // Only restore missing members of a known project and a known subset.
    // The adapter still has to prove each sequence is available in Resolve.
    QList<QUuid> missing() const {
        if(!waiting || !splitter || active.isNull())return {};
        QList<QUuid> ids;
        int blanks=0;
        const auto entries=saved["views"].toArray();
        if(entries.size()>32)return {};
        for(const auto &value:entries) {
            const auto entry=value.toObject();
            const auto id=QUuid(entry["id"].toString());
            const int size=entry["size"].toInt();
            if(size<1 || size>65536)return {};
            if(id.isNull() && entry["empty"].toBool())++blanks;
            else if(id.isNull() || ids.contains(id))return {};
            else ids.append(id);
        }
        for(int i=0;i<splitter->count();++i) {
            auto *view=paneAt(i);
            if(!view || !view->isVisible())return {};
            const auto id=identify(view);
            if(id.isNull() && empty && empty(view) && blanks>0)--blanks;
            else if(!ids.removeOne(id))return {};
        }
        for(int i=0;i<blanks;++i)ids.append(QUuid{});
        return ids;
    }
    void membershipChanged() {
        if(!waiting && splitter && (splitter->count()>1 || saved["views"].toArray().size()>1))remember();
    }
    bool orient(Qt::Orientation next) {
        if(!splitter || splitter->count()<2 || !fits(next))return false;
        if(splitter->orientation()==next)return true;
        const auto sizes=splitter->sizes();
        if(!usableSizes(sizes))return false;
        splitter->setOrientation(next);
        splitter->setSizes(sizes);
        remember();
        return true;
    }
    bool place(QWidget *source,QWidget *target,DropPlacement edge) {
        if(!splitter || !source || source==target || !target ||
           edge==DropPlacement::None || edge==DropPlacement::Tab)return false;
        const auto from=indexOf(source),to=indexOf(target);
        if(from<0 || to<0 || source->isHidden() || target->isHidden())return false;
        if(!dock(source) || !dock(target))return false;
        const auto orientation=edge==DropPlacement::Left || edge==DropPlacement::Right?
                               Qt::Horizontal:Qt::Vertical;
        const bool before=edge==DropPlacement::Left || edge==DropPlacement::Above;
        const int destination=to-(from<to?1:0)+(before?0:1);
        auto sizes=splitter->sizes();
        if(!usableSizes(sizes))return false;
        if(from==destination && splitter->orientation()==orientation) {
            remember();
            return true;
        }
        if(!fits(orientation))return false;
        const bool updates=splitter->updatesEnabled();
        if(updates)splitter->setUpdatesEnabled(false);
        if(splitter->orientation()!=orientation)splitter->setOrientation(orientation);
        if(from!=destination) {
            sizes.move(from,destination);
            splitter->insertWidget(destination,source);
        }
        splitter->setSizes(sizes);
        if(updates)splitter->setUpdatesEnabled(true);
        remember();
        return true;
    }
    void settle(bool removed) {
        if(removed) {
            waiting=false;
            // Closing the last docked pane must leave a usable main view.
            if(floats.active()) {
                QWidget *fallback=nullptr;
                for(int i=0;i<splitter->count();++i) {
                    auto *pane=paneAt(i);
                    if(floating(pane))fallback=pane;
                    else if(pane->isVisible()){fallback=nullptr;break;}
                }
                if(fallback)dock(fallback);
            }
            remember();
        } else if(waiting) {
            waiting=!restore();
        }
    }
    void remember() {
        if(!splitter || active.isNull() || transferring)return;
        const auto sizes=splitter->sizes();
        QJsonArray items;
        QSet<QUuid> seen;
        for(int i=0;i<splitter->count();++i) {
            auto *pane=paneAt(i);
            if(!pane)return;
            const auto uid=identify(pane);
            const auto frame=floats.geometry(pane);
            const int extent=frame.isValid()?(splitter->orientation()==Qt::Horizontal?frame.width():frame.height()):sizes.value(i);
            if(extent<=0 || seen.contains(uid))return;
            if(uid.isNull()) {
                if(!empty || !empty(pane) || frame.isValid())return;
            } else seen.insert(uid);
            QJsonObject item{{"id",uid.toString(QUuid::WithoutBraces)},{"size",extent}};
            if(uid.isNull())item["empty"]=true;
            if(frame.isValid())item["window"]=QJsonArray{frame.x(),frame.y(),frame.width(),frame.height()};
            items.append(item);
        }
        const QJsonObject next{{"version",1},{"horizontal",splitter->orientation()==Qt::Horizontal},{"views",items}};
        waiting=false;
        if(saved==next)return;
        saved=next;
        saveTimer.start(200);
    }
    bool restore() {
        if(!splitter || saved.isEmpty() || floats.active())return false;
        QScopedValueRollback<bool> guard(transferring,true);
        QHash<QUuid,QWidget *> current;
        QList<QWidget *> blanks;
        for(int i=0;i<splitter->count();++i) {
            auto *widget=splitter->widget(i);
            const auto id=identify(widget);
            if(widget->isHidden() || current.contains(id))return false;
            if(id.isNull() && empty && empty(widget))blanks.append(widget);
            else if(id.isNull())return false;
            else current.insert(id,widget);
        }
        QList<QWidget *> order;
        QList<int> sizes;
        QHash<QWidget *,QRect> windows;
        for(const auto &value:saved["views"].toArray()) {
            const auto entry=value.toObject();
            const auto id=QUuid(entry["id"].toString());
            const bool blank=id.isNull() && entry["empty"].toBool();
            if(blank?blanks.isEmpty():!current.contains(id))continue;
            const auto extent=entry["size"].toInt();
            if(extent<1 || extent>65536)return false;
            auto *pane=blank?blanks.takeFirst():current.take(id);
            order.append(pane);
            const auto frame=entry["window"].toArray();
            if(frame.size()==4) {
                const QRect bounds(frame[0].toInt(),frame[1].toInt(),frame[2].toInt(),frame[3].toInt());
                if(bounds.isValid() && bounds.width()<=16384 && bounds.height()<=16384)
                    windows.insert(pane,bounds);
            }
            sizes.append(extent);
        }
        if(!blanks.isEmpty() || !current.isEmpty() || order.size()!=splitter->count() ||
           order.size()!=saved["views"].toArray().size())return false;
        const auto orientation=saved["horizontal"].toBool()?Qt::Horizontal:Qt::Vertical;
        if(!fits(orientation) || splitter->sizes().contains(0))return false;
        if(splitter->orientation()!=orientation)splitter->setOrientation(orientation);
        for(int i=0;i<order.size();++i)if(splitter->widget(i)!=order[i])splitter->insertWidget(i,order[i]);
        splitter->setSizes(sizes);
        for(auto *pane:order)if(windows.contains(pane) && canDetach(pane))
            floats.detach(splitter,pane,windows.value(pane));
        return true;
    }
    void flush() {
        if(!saveTimer.isActive() || active.isNull())return;
        saveTimer.stop();
        if(QDir().mkpath(directory))AtomicJsonFile::write(path(),saved);
    }
private:
    bool waiting=false;
    bool transferring=false;
    TimelinePaneFloats floats;
    bool usableSizes(const QList<int> &sizes) const {
        if(sizes.size()!=splitter->count())return false;
        for(int i=0;i<sizes.size();++i)
            if(sizes[i]<=0 && !floating(paneAt(i)))return false;
        return true;
    }
    bool fits(Qt::Orientation orientation) const {
        const int extent=orientation==Qt::Horizontal?splitter->width():splitter->height();
        int required=-splitter->handleWidth();
        for(int i=0;i<splitter->count();++i) {
            const auto *view=splitter->widget(i);
            if(view->isHidden())continue;
            required+=splitter->handleWidth();
            const auto minimum=view->minimumSize().expandedTo(view->minimumSizeHint());
            required+=orientation==Qt::Horizontal?minimum.width():minimum.height();
        }
        return required<=extent;
    }
    Identity identify;
    QString directory;
    QUuid active;
    QPointer<QSplitter> splitter;
    QTimer saveTimer;
    QJsonObject saved;
    QString path() const {return directory+"/"+active.toString(QUuid::WithoutBraces)+".json";}
};
}
