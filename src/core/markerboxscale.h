// SPDX-License-Identifier: MIT
#pragma once
#include <QSize>
#include <QtGlobal>

namespace Unbound {
// Zoom can compact an untouched timecode pin. An explicit click or resize
// takes precedence for the session. Only the full size is saved.
class MarkerBoxScale {
public:
    struct Display {
        QSize size;
        bool compact=false;
    };
    QSize full{330,156};
    qreal reference=0;
    enum class Mode {Automatic,Expanded,Compact};
    Mode mode=Mode::Automatic;
    bool follows=true;
    static constexpr int minimumWidth=120;
    static constexpr int previewHeight=26;
    void resize(QSize size,qreal step) {
        full=size;
        if(step>0)reference=step;
        mode=Mode::Expanded;
    }
    void toggle(bool compact) {
        mode=compact?Mode::Expanded:Mode::Compact;
    }
    Display display(qreal step,int markerWidth=0) {
        if(step>0 && reference<=0)reference=step;
        const bool narrow=markerWidth>0 ? markerWidth<full.width() :
                          step>0 && step<reference*.75;
        if(mode==Mode::Expanded || (mode==Mode::Automatic && (!follows || !narrow)))return {full};
        return {{minimumWidth,previewHeight},true};
    }
};
}
