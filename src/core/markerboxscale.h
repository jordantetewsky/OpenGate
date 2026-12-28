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
    void resize(QSize size,qreal step) {
        full=size;
        if(step>0)reference=step;
        expanded=false;
    }
    Display display(qreal step) {
        if(step<=0 || !follows || expanded)return {full};
        if(reference<=0)reference=step;
        const qreal ratio=qMin(1.,step/reference);
        if(ratio<.75)return {{qBound(110,qRound(full.width()*ratio),180),26},true};
        const qreal factor=qRound(ratio*20)/20.;
        return {full*factor,false,factor};
    }
};
}
