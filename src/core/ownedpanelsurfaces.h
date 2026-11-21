// SPDX-License-Identifier: MIT
#pragma once
#include <QList>
#include <QString>
#include <QWidget>
#include <functional>
namespace Unbound {
// Routes owned surface construction/recall through one registry. Placement,
// persistence and hide/show still belong to the existing ManagedPanelSession.
class OwnedPanelSurfaces {
public:
    struct Entry {
        QString id,label;bool layoutIndependent=false;
        std::function<QWidget *(QWidget *,QString &)> ensure;
        std::function<void()> recalled;
        bool applicationWide=false;
    };
    void add(Entry entry){entries.append(std::move(entry));}
    const QList<Entry> &all() const {return entries;}
    bool contains(const QString &id) const {return find(id)!=nullptr;}
    bool applicationWide(const QString &id) const {
        const auto entry=find(id);return entry && entry->applicationWide;
    }
    QWidget *owner(const QString &id,QWidget *page,QWidget *applicationWindow) const {
        return applicationWide(id)?applicationWindow:page;
    }
    bool ensure(const QString &id,QWidget *page,QString &error) const {
        const auto entry=find(id);return !entry || (entry->ensure && entry->ensure(page,error));
    }
    void recall(const QString &id) const {if(const auto entry=find(id))if(entry->recalled)entry->recalled();}
private:
    QList<Entry> entries;
    const Entry *find(const QString &id) const {for(const auto &entry:entries)if(entry.id==id)return &entry;return nullptr;}
};
}
