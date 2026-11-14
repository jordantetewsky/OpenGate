// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativereports.h"
#include "../../core/speededitorhidreports.h"
#include <QJsonObject>
#include <QJsonArray>
#include <map>
#include <functional>

namespace Unbound {
// GUI-thread decoding and serialization of raw reports. Each native device has
// its own pressed-set history; recording/registration lifetimes live elsewhere.
class SpeedEditorReportStream {
public:
    void reset() {pressed.clear();consumed=0;errors=0;}
    std::vector<QJsonObject> drain(const std::function<int(std::uintptr_t)> &deviceOrdinal) {
        std::vector<QJsonObject> result;
        for(const auto &e:MacSpeedEditorReports::drain()) {
            QJsonArray decoded;
            if(e.result==0 && e.length==e.copied)for(const auto &r:SpeedEditorHidReports::decode(e.bytes.data(),e.copied)) {
                QJsonObject item{{"id",int(r.id)},{"offset",int(r.offset)}};
                using Kind=SpeedEditorHidReports::Report::Kind;
                if(r.kind==Kind::Buttons) {
                    const auto edges=pressed[e.device].update(r.keys);
                    item.insert("kind","buttons");item.insert("baseline",edges.baseline);
                    item.insert("pressed",keys(r.keys));item.insert("down",keys(edges.down));item.insert("up",keys(edges.up));
                } else if(r.kind==Kind::Dial) {
                    item.insert("kind","dial");item.insert("flags",int(r.flags));
                    item.insert("units",r.dialUnits);item.insert("movement",double(r.dialUnits)/4096.0);
                    item.insert("counter",int(r.counter));
                } else item.insert("kind",r.kind==Kind::Auxiliary?"auxiliary":r.kind==Kind::Truncated?"truncated":"unknown");
                decoded.append(item);
            }
            if(e.result!=0)++errors;
            result.push_back({{"index",double(consumed++)},{"ticks",QString::number(e.ticks)},
                {"device",deviceOrdinal(e.device)},{"thread",QString::number(e.thread)},
                {"result",e.result},{"report_type",e.reportType},{"report_id",int(e.reportID)},
                {"length",double(e.length)},{"copied",int(e.copied)},
                {"raw",QString::fromLatin1(QByteArray(reinterpret_cast<const char *>(e.bytes.data()),int(e.copied)).toHex())},
                {"decoded",decoded}});
        }
        return result;
    }
    std::uint64_t count() const {return consumed;}
    std::uint64_t errorCount() const {return errors;}
private:
    std::map<std::uintptr_t,SpeedEditorHidReports::PressedSet> pressed;
    std::uint64_t consumed=0,errors=0;
    static QJsonArray keys(const std::vector<std::uint16_t> &values) {
        QJsonArray result;for(const auto value:values)result.append(int(value));return result;
    }
};
}
