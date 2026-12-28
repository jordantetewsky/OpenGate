// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "droppolicy.h"
#include "settingsprofile.h"
#include <QJsonArray>
#include <QSet>
#include <QHash>
#include <QPointer>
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
    explicit TimelineStackLayout(Identity identify,QString directory=settingsProfilePath("TimelineStacks"))
        :identify(std::move(identify)),directory(std::move(directory)) {
        saveTimer.setSingleShot(true);
        connect(&saveTimer,&QTimer::timeout,this,[this]{flush();});
    }
    ~TimelineStackLayout() override {flush();}
    void attach(QSplitter *next,QUuid project) {
        if(next==splitter && project==active)return;
        flush();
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
        waiting=saved["views"].toArray().size()>1 && !restore();
    }
    QSplitter *owner() const {return splitter;}
    QUuid project() const {return active;}
    // Only restore missing members of a known project and a known subset.
    // The adapter still has to prove each sequence is available in Resolve.
    QList<QUuid> missing() const {
        if(!waiting || !splitter || active.isNull())return {};
        QList<QUuid> ids;
        const auto entries=saved["views"].toArray();
        if(entries.size()>32)return {};
        for(const auto &value:entries) {
            const auto entry=value.toObject();
            const auto id=QUuid(entry["id"].toString());
            const int size=entry["size"].toInt();
            if(id.isNull() || ids.contains(id) || size<1 || size>65536)return {};
            ids.append(id);
        }
        for(int i=0;i<splitter->count();++i) {
            auto *view=splitter->widget(i);
            if(!view->isVisible() || !ids.removeOne(identify(view)))return {};
        }
        return ids;
    }
    bool orient(Qt::Orientation next) {
        if(!splitter || splitter->count()<2 || !fits(next))return false;
        if(splitter->orientation()==next)return true;
        const auto sizes=splitter->sizes();
        if(sizes.contains(0))return false;
        splitter->setOrientation(next);
        splitter->setSizes(sizes);
        remember();
        return true;
    }
    bool place(QWidget *source,QWidget *target,DropPlacement edge) {
        if(!splitter || !source || source==target || !target ||
           edge==DropPlacement::None || edge==DropPlacement::Tab)return false;
        const auto from=splitter->indexOf(source),to=splitter->indexOf(target);
        if(from<0 || to<0 || source->isHidden() || target->isHidden())return false;
        const auto orientation=edge==DropPlacement::Left || edge==DropPlacement::Right?
                               Qt::Horizontal:Qt::Vertical;
        const bool before=edge==DropPlacement::Left || edge==DropPlacement::Above;
        const int destination=to-(from<to?1:0)+(before?0:1);
        auto sizes=splitter->sizes();
        if(sizes.size()!=splitter->count() || sizes.contains(0))return false;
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
            remember();
        } else if(waiting) {
            waiting=!restore();
        }
    }
    void remember() {
        if(!splitter || active.isNull())return;
        const auto sizes=splitter->sizes();
        QJsonArray items;
        QSet<QUuid> seen;
        for(int i=0;i<splitter->count();++i) {
            const auto uid=identify(splitter->widget(i));
            if(uid.isNull() || seen.contains(uid) || sizes.value(i)<=0)return;
            seen.insert(uid);
            items.append(QJsonObject{{"id",uid.toString(QUuid::WithoutBraces)},{"size",sizes[i]}});
        }
        const QJsonObject next{{"version",1},{"horizontal",splitter->orientation()==Qt::Horizontal},{"views",items}};
        waiting=false;
        if(saved==next)return;
        saved=next;
        saveTimer.start(200);
    }
    bool restore() {
        if(!splitter || splitter->count()<2 || saved.isEmpty())return false;
        QHash<QUuid,QWidget *> current;
        for(int i=0;i<splitter->count();++i) {
            auto *widget=splitter->widget(i);
            const auto id=identify(widget);
            if(id.isNull() || current.contains(id) || widget->isHidden())return false;
            current.insert(id,widget);
        }
        QList<QWidget *> order;
        QList<int> sizes;
        for(const auto &value:saved["views"].toArray()) {
            const auto entry=value.toObject();
            const auto id=QUuid(entry["id"].toString());
            if(!current.contains(id))continue;
            const auto extent=entry["size"].toInt();
            if(extent<1 || extent>65536)return false;
            order.append(current.take(id));
            sizes.append(extent);
        }
        if(!current.isEmpty() || order.size()!=splitter->count() ||
           order.size()!=saved["views"].toArray().size())return false;
        const auto orientation=saved["horizontal"].toBool()?Qt::Horizontal:Qt::Vertical;
        if(!fits(orientation) || splitter->sizes().contains(0))return false;
        if(splitter->orientation()!=orientation)splitter->setOrientation(orientation);
        for(int i=0;i<order.size();++i)if(splitter->widget(i)!=order[i])splitter->insertWidget(i,order[i]);
        splitter->setSizes(sizes);
        return true;
    }
    void flush() {
        if(!saveTimer.isActive() || active.isNull())return;
        saveTimer.stop();
        if(QDir().mkpath(directory))AtomicJsonFile::write(path(),saved);
    }
private:
    bool waiting=false;
    bool fits(Qt::Orientation orientation) const {
        const int extent=orientation==Qt::Horizontal?splitter->width():splitter->height();
        int required=(splitter->count()-1)*splitter->handleWidth();
        for(int i=0;i<splitter->count();++i) {
            const auto *view=splitter->widget(i);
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
