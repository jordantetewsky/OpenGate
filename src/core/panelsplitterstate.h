// SPDX-License-Identifier: MIT
#pragma once
#include <QEvent>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QSplitter>
#include <QSet>
#include <QTimer>
#include <functional>

namespace Unbound {
// Binds explicitly opted-in content divider proportions to the existing panel
// snapshot. Native splitters are untouched; there is no independent file writer.
class PanelSplitterState : public QObject {
public:
    PanelSplitterState() {
        restoreTimer.setSingleShot(true);
        connect(&restoreTimer,&QTimer::timeout,this,[this]{
            for(auto splitter:splitters)if(splitter && splitter->isVisible() && pending.remove(splitter))apply(splitter);
        });
    }
    ~PanelSplitterState(){release();}
    std::function<void()> changed;
    void attach(QWidget *surface) {
        if(surface==root)return;
        release();root=surface;
        if(!surface)return;
        for(auto splitter:surface->findChildren<QSplitter *>()) {
            if(!splitter->property("openGatePersistSplitter").toBool() || splitter->objectName().isEmpty())continue;
            splitters.append(splitter);splitter->installEventFilter(this);
            if(saved.contains(splitter->objectName()))pending.insert(splitter);
            connections.append(QObject::connect(splitter,&QSplitter::splitterMoved,this,[this,splitter]{
                pending.remove(splitter);
                saved=snapshot()["content_splitters"].toObject();if(changed)changed();
            }));
        }
        if(!pending.isEmpty())restoreTimer.start(0);
    }
    QJsonObject snapshot() const {
        auto value=saved;
        for(auto splitter:splitters)if(splitter) {
            if(pending.contains(splitter))continue;
            const auto sizes=splitter->sizes();int total=0;for(int size:sizes)total+=size;
            if(total<=0)continue;
            QJsonArray weights;for(int size:sizes)weights.append(double(size)/total);
            value[splitter->objectName()]=weights;
        }
        return value.isEmpty()?QJsonObject{}:QJsonObject{{"content_splitters",value}};
    }
    void restore(const QJsonObject &value) {
        saved=value["content_splitters"].toObject();
        for(auto splitter:splitters)if(splitter && saved.contains(splitter->objectName()))pending.insert(splitter);
        if(!pending.isEmpty())restoreTimer.start(0);
    }
    void release() {
        if(root)saved=snapshot()["content_splitters"].toObject();
        restoreTimer.stop();pending.clear();
        for(auto splitter:splitters)if(splitter)splitter->removeEventFilter(this);
        for(const auto &connection:connections)QObject::disconnect(connection);
        connections.clear();splitters.clear();root=nullptr;
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(pending.contains(object) && (event->type()==QEvent::Show || event->type()==QEvent::Resize))restoreTimer.start(0);
        return false;
    }
private:
    QPointer<QWidget> root;
    QList<QPointer<QSplitter>> splitters;
    QList<QMetaObject::Connection> connections;
    QJsonObject saved;
    QSet<QObject *> pending;
    QTimer restoreTimer;
    void apply(QSplitter *splitter) {
        const auto weights=saved[splitter->objectName()].toArray();
        if(weights.size()!=splitter->count() || weights.isEmpty())return;
        int available=0;for(int size:splitter->sizes())available+=size;
        if(available<=0)return;
        QList<int> sizes;double total=0;
        for(const auto &value:weights) {
            const double weight=value.toDouble(-1);
            if(!qIsFinite(weight) || weight<=0 || weight>1)return;
            total+=weight;sizes.append(qMax(1,qRound(weight*available)));
        }
        if(qAbs(total-1.)>.001)return;
        splitter->setSizes(sizes);
    }
};
}
