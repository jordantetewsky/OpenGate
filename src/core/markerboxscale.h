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
        if(ratio<.5)return {{qMin(240,full.width()),52},true};
        const qreal scale=qMax(.65,ratio);
        return {(full*scale).expandedTo({230,112})};
    }
};
}
