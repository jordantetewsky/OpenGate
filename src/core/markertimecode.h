// SPDX-License-Identifier: MIT
#pragma once
#include <QRegularExpression>
#include <QString>
#include <optional>

namespace Unbound {
// A duration is a count of frames. The end boundary is the first frame
// after the range. Keep the native start offset and drop-frame convention.
struct MarkerTimecode {
    int rate=0;
    bool drop=false;
    static int nominal(double rate) {
        for(int candidate:{24,25,30,48,50,60,100,120})
            if(qAbs(rate-candidate)<.001 || qAbs(rate-candidate*1000./1001)<.001)return candidate;
        return 0;
    }
    static std::optional<MarkerTimecode> parse(const QString &native,int rate) {
        if(!rate)return {};
        const bool drop=native.contains(';');
        if(drop && rate!=30 && rate!=60)return {};
        const MarkerTimecode result{rate,drop};
        if(!result.count(native))return {};
        return result;
    }
    std::optional<qint64> count(const QString &native) const {
        static const QRegularExpression pattern("^(\\d{1,3}):(\\d{2}):(\\d{2})([:;])(\\d{2,3})$");
        const auto match=pattern.match(native);
        if(!match.hasMatch() || (match.captured(4)==";")!=drop || rate<=0)return {};
        const int hours=match.captured(1).toInt(),minutes=match.captured(2).toInt();
        const int seconds=match.captured(3).toInt(),frames=match.captured(5).toInt();
        if(minutes>59 || seconds>59 || frames>=rate)return {};
        const int skipped=drop?rate/15:0;
        if(drop && minutes%10 && !seconds && frames<skipped)return {};
        const int totalMinutes=hours*60+minutes;
        return qint64(totalMinutes*60+seconds)*rate+frames-skipped*(totalMinutes-totalMinutes/10);
    }
    QString format(qint64 frame) const {
        if(frame<0 || rate<=0)return {};
        if(drop) {
            const int skipped=rate/15;
            const int ten=rate*600-9*skipped;
            const auto remainder=frame%ten;
            frame+=frame/ten*9*skipped;
            if(remainder>=skipped)frame+=skipped*((remainder-skipped)/(rate*60-skipped));
        }
        const auto seconds=frame/rate;
        return QString("%1:%2:%3%4%5").arg(seconds/3600,2,10,QChar('0'))
            .arg(seconds/60%60,2,10,QChar('0')).arg(seconds%60,2,10,QChar('0'))
            .arg(drop?";":":").arg(frame%rate,2,10,QChar('0'));
    }
    QString end(const QString &start,qint64 duration) const {
        const auto first=count(start);
        return first && duration>1?format(*first+duration):QString{};
    }
};
}
