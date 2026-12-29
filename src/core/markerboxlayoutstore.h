// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include <QPoint>
#include <QSize>
#include <QHash>

namespace Unbound {
// Layout belongs to the sequence. The native marker remains the sole
// source of text, color and duration, including after a restart.
class MarkerBoxLayoutStore {
public:
    struct Layout {
        qint64 frame=0;
        QPoint position,window;
        QSize size;
        int placement=0;
        bool floating=false;
        qreal referenceZoom=0;
        bool followsZoom=true;
    };
    using Layouts=QHash<qint64,Layout>;
    explicit MarkerBoxLayoutStore(QString path):path(std::move(path)) {}
    Layouts load(const QString &sequence) const {
        Layouts result;
        const auto boxes=read().value(sequence).toObject();
        for(auto it=boxes.begin();it!=boxes.end();++it) {
            bool valid=false;
            const auto marker=it.key().toLongLong(&valid);
            if(!valid || marker<0 || marker>INT32_MAX)continue;
            const auto data=it.value().toObject();
            Layout item;
            item.frame=data["frame"].toInt(-1);
            item.position={data["x"].toInt(),data["y"].toInt()};
            item.window={data["left"].toInt(),data["top"].toInt()};
            item.size={data["width"].toInt(),data["height"].toInt()};
            item.placement=data["placement"].toInt(-1);
            item.floating=data["floating"].toBool();
            item.referenceZoom=qMax(0.,data["referenceZoom"].toDouble());
            item.followsZoom=data["followsZoom"].toBool(true);
            if(item.frame<0 || item.size.width()<156 || item.size.height()<76 ||
               item.size.width()>8192 || item.size.height()>8192 ||
               (item.placement!=0 && item.placement!=1 && item.placement!=3))continue;
            result.insert(marker,item);
        }
        return result;
    }
    bool save(const QString &sequence,const Layouts &items) const {
        if(sequence.isEmpty())return false;
        QJsonObject boxes;
        for(auto it=items.cbegin();it!=items.cend();++it) {
            const auto &item=it.value();
            boxes.insert(QString::number(it.key()),QJsonObject{
                {"frame",double(item.frame)},{"x",item.position.x()},{"y",item.position.y()},
                {"left",item.window.x()},{"top",item.window.y()},{"width",item.size.width()},
                {"height",item.size.height()},{"placement",item.placement},{"floating",item.floating},
                {"referenceZoom",item.referenceZoom},{"followsZoom",item.followsZoom}});
        }
        auto all=read();
        if(boxes.isEmpty())all.remove(sequence);
        else all.insert(sequence,boxes);
        return QDir().mkpath(QFileInfo(path).absolutePath()) && AtomicJsonFile::write(path,all);
    }
private:
    QString path;
    QJsonObject read() const {
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly) || file.size()>4*1024*1024)return {};
        return QJsonDocument::fromJson(file.readAll()).object();
    }
};
}
