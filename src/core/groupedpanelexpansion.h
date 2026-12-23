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
    ~GroupedPanelExpansion(){restore();}
    QWidget *surface() const {return overlay;}
    bool begin(QWidget *cell,const QRect &initialBounds={}) {
        if(overlay || !cell || !cell->layout())return false;
        SourceTransportTransfer transport(cell,"expand");
        origin=cell;
        overlay=new QWidget(cell->window());
        overlay->setObjectName("openGateExpandedPanel");
        overlay->setWindowTitle(cell->windowTitle());
        overlay->setAutoFillBackground(true);
        overlay->setGeometry(initialBounds.isValid()?initialBounds:QRect(cell->mapTo(cell->window(),QPoint()),cell->size()));
        // Native docked siblings can paint above an alien QWidget. Give the
        // temporary child the same native ordering/clipping as retained cells.
        setNativeGroupSurfaceClipping(overlay);
        overlay->setLayout(cell->layout());
        return true;
    }
    void restore() {
        if(!overlay)return;
        SourceTransportTransfer transport(overlay,"restore");
        QPointer<QWidget> focus=QApplication::focusWidget();
        const bool focused=focus && overlay->isAncestorOf(focus);
        if(origin && overlay->layout())origin->setLayout(overlay->layout());
        overlay->hide();overlay->deleteLater();overlay=nullptr;origin=nullptr;
        if(focused && focus)focus->setFocus(Qt::OtherFocusReason);
    }
    void abandonForQuit(){overlay=nullptr;origin=nullptr;}
private:
    QPointer<QWidget> origin,overlay;
};
}
