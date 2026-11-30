// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QPointer>
#include <QWidget>
namespace Unbound {
// Borrow one group's content layout into a child of the same workspace window.
// The retained cell stays in its splitter/tab slot; no OS window is created.
class GroupedPanelExpansion {
public:
    ~GroupedPanelExpansion(){restore();}
    QWidget *surface() const {return overlay;}
    bool begin(QWidget *cell) {
        if(overlay || !cell || !cell->layout())return false;
        origin=cell;
        overlay=new QWidget(cell->window());
        overlay->setObjectName("openGateExpandedPanel");
        overlay->setWindowTitle(cell->windowTitle());
        overlay->setAutoFillBackground(true);
        overlay->setGeometry(QRect(cell->mapTo(cell->window(),QPoint()),cell->size()));
        overlay->setLayout(cell->layout());
        return true;
    }
    void restore() {
        if(!overlay)return;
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
