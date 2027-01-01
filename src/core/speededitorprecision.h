// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "gesturespeed.h"
#include <array>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QPointer>

namespace Unbound {
// Live wheel preferences are independent of assignment drafts. Keep them in
// a companion file so a speed change never republishes the hardware bindings.
class SpeedEditorPrecision : public QObject {
public:
    enum class Operation { Jog, Drag, Trim, Roll, Slip, Count, Vertical };
    using Mode=GestureSpeed::Mode;
    static constexpr int count=int(Operation::Count);
    using Rates=std::array<Mode,count>;
    static QString label(Operation operation) {
        if(operation==Operation::Vertical)return "Vertical Drag · ½ turn per track";
        static const QStringList labels{"Jog / Scrub","Horizontal Drag","Trim","Roll","Slip"};
        return labels.value(int(operation));
    }
    static QString id(Operation operation) {
        static const QStringList ids{"jog","drag","trim","roll","slip"};
        return ids.value(int(operation));
    }
    static Operation operation(const QString &command) {
        if(command.startsWith("vertical-drag-"))return Operation::Vertical;
        if(command=="speed-editor.native.move" || command.startsWith("horizontal-drag-"))return Operation::Drag;
        if(command.startsWith("speed-editor.native.trim-"))return Operation::Trim;
        if(command=="speed-editor.native.roll")return Operation::Roll;
        if(command.startsWith("speed-editor.native.slip-"))return Operation::Slip;
        return Operation::Jog;
    }
    explicit SpeedEditorPrecision(QString path):path(std::move(path)) {
        QFile file(this->path);
        if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly) || file.size()>1024*1024){failed=true;return;}
        original=file.readAll();
        const auto root=QJsonDocument::fromJson(original).object();
        if(root["version"].toInt()!=1 || !root["profiles"].isObject()){failed=true;return;}
        settings=root["profiles"].toObject();
    }
    void selectProfile(const QString &id) {
        if(id==profile)return;
        profile=id;
        active=Operation::Jog;
        const auto row=settings[id].toObject();
        expanded=row["expanded"].toBool();
        for(int i=0;i<count;++i)
            rates[i]=Mode(qBound(0,row[SpeedEditorPrecision::id(Operation(i))].toInt(1),2));
        notify(true);
    }
    Mode mode(Operation operation) const {return int(operation)<count?rates[int(operation)]:Mode::Normal;}
    Operation current() const {return active;}
    bool isExpanded() const {return expanded;}
    void activate(Operation operation) {
        if(active==operation)return;
        active=operation;
        notify();
    }
    bool select(Operation operation,Mode value) {
        if(int(operation)>=count)return false;
        if(mode(operation)==value)return true;
        if(!write(id(operation),int(value)))return false;
        rates[int(operation)]=value;
        notify(true);
        return true;
    }
    bool cycle() {return select(active,Mode((int(mode(active))+1)%3));}
    bool expand(bool value) {
        if(expanded==value)return true;
        if(!write("expanded",value))return false;
        expanded=value;
        notify();
        return true;
    }
    void observe(QObject *owner,std::function<void()> callback) {
        viewer=owner;
        refresh=std::move(callback);
    }
    std::function<void(const Rates &)> ratesChanged;
    // One accumulator per wheel. A change of operation or rate never carries
    // a partial step into another edit.
    class Motion {
    public:
        void reset(){steps.reset();operation=Operation::Count;}
        int scale(Operation next,Mode mode,int delta) {
            if(next!=operation)reset();
            operation=next;
            return steps.scaleRate(next==Operation::Drag?GestureSpeed::Action::Drag:GestureSpeed::Action::Jog,mode,delta);
        }
    private:
        GestureSpeed::Motion steps;
        Operation operation=Operation::Count;
    };
private:
    QString path,profile;
    QByteArray original;
    QJsonObject settings;
    Rates rates{Mode::Normal,Mode::Normal,Mode::Normal,Mode::Normal,Mode::Normal};
    Operation active=Operation::Jog;
    bool expanded=false,failed=false;
    QPointer<QObject> viewer;
    std::function<void()> refresh;
    void notify(bool changed=false) {
        if(changed && ratesChanged)ratesChanged(rates);
        if(viewer && refresh)refresh();
    }
    bool write(const QString &key,QJsonValue value) {
        if(failed || profile.isEmpty() || !QDir().mkpath(QFileInfo(path).absolutePath()))return false;
        QLockFile lock(path+".lock");
        if(!lock.tryLock(0))return false;
        QFile disk(path);
        if(disk.exists() && (!disk.open(QIODevice::ReadOnly) || disk.readAll()!=original))return false;
        if(!disk.exists() && !original.isEmpty())return false;
        auto next=settings;
        auto row=next[profile].toObject();
        row[key]=value;
        next[profile]=row;
        const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"profiles",next}}).toJson();
        if(!AtomicJsonFile::replace(path,bytes))return false;
        original=bytes;
        settings=next;
        return true;
    }
};
}
