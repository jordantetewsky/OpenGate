// SPDX-License-Identifier: MIT
#pragma once
#include <QSize>
#include <QtMath>

namespace Unbound {
// The authored dimensions and reference zoom are persisted together. Only
// the displayed size changes during a zoom. Screen pins and floating boxes
// have no timeline scale, so they use the authored dimensions.
class MarkerBoxScale {
public:
    struct Display {
        QSize size;
        bool compact=false;
        qreal factor=1;
    };
    QSize full{330,156};
    qreal reference=0;
    bool expanded=false;
    bool follows=true;
    static constexpr int minimumWidth=16;
    qreal manualStep=0;
    void resize(QSize size,qreal step) {
        full=size;
        if(step>0)reference=step;
        manualStep=step;
        expanded=false;
    }
    Display display(qreal step,int markerWidth=0) {
        if(!follows || expanded)return {full};
        if(manualStep>0 && step==manualStep)return {full};
        manualStep=0;
        if(markerWidth>0) {
            const int width=qBound(minimumWidth,markerWidth,full.width());
            const qreal ratio=qreal(width)/full.width();
            if(ratio<.75 || width<230)return {{width,26},true};
            return {{width,qRound(full.height()*ratio)},false,ratio};
        }
        if(step<=0)return {full};
        if(reference<=0)reference=step;
        const qreal ratio=qMin(1.,step/reference);
        if(ratio<.75)return {{qBound(minimumWidth,qRound(full.width()*ratio),180),26},true};
        const qreal factor=qRound(ratio*20)/20.;
        return {full*factor,false,factor};
    }
};
}
