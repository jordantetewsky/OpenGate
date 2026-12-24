// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QPointer>
#include <QWidget>
#include "sourceplayerpresentation.h"
#include "../platform/nativewindowcontract.h"
namespace Unbound {
// Borrow one group's content layout into a child of the same workspace window.
// The retained cell stays in its splitter/tab slot; no OS window is created.
class GroupedPanelExpansion {
public:
    ~GroupedPanelExpansion(){restore();if(retained)retained->deleteLater();}
    QWidget *surface() const {return overlay;}
    bool begin(QWidget *cell,const QRect &initialBounds={}) {
        if(overlay || !cell || !cell->layout())return false;
        SourceTransportTransfer transport(cell,"expand");
        origin=cell;
        // The native child is expensive to create and register with the OS.
        // Keep it parked in the same window between toggles. The retained
        // origin is still the only owner of the panel layout while restored.
        if(retained && retained->parentWidget()!=cell->window()) {
            retained->deleteLater();retained=nullptr;
        }
        if(retained) {
            overlay=retained;retained=nullptr;
        } else {
            overlay=new QWidget(cell->window());
            overlay->setObjectName("openGateExpandedPanel");
            overlay->setAutoFillBackground(true);
            // Native docked siblings can paint above an alien QWidget. Use
            // the same ordering and clipping as retained cells.
            setNativeGroupSurfaceClipping(overlay);
        }
        overlay->setWindowTitle(cell->windowTitle());
        overlay->setGeometry(initialBounds.isValid()?initialBounds:QRect(cell->mapTo(cell->window(),QPoint()),cell->size()));
        overlay->setLayout(cell->layout());
        return true;
    }
    void restore() {
        if(!overlay)return;
        SourceTransportTransfer transport(overlay,"restore");
        QPointer<QWidget> focus=QApplication::focusWidget();
        const bool focused=focus && overlay->isAncestorOf(focus);
        if(origin && overlay->layout())origin->setLayout(overlay->layout());
        overlay->hide();
        if(origin && !overlay->layout())retained=overlay;
        else overlay->deleteLater();
        overlay=nullptr;origin=nullptr;
        if(focused && focus)focus->setFocus(Qt::OtherFocusReason);
    }
    void abandonForQuit(){overlay=nullptr;retained=nullptr;origin=nullptr;}
private:
    QPointer<QWidget> origin,overlay,retained;
};
}
