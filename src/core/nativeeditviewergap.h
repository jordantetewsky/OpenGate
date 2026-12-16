// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QScopedValueRollback>
#include <QTimer>
#include <QWidget>
#include "diagnostics.h"

namespace Unbound {
// Resolve positions this Edit row without a QLayout. Resize its adjacent native
// pane into a confirmed empty viewer slot while the slot is collapsed.
class NativeEditViewerGap : public QObject {
public:
    NativeEditViewerGap() {
        settle.setSingleShot(true);
        connect(&settle,&QTimer::timeout,this,[this] { apply(); });
    }
    ~NativeEditViewerGap() override { clear(); }
    void observe(QWidget *viewer) {
        if (!viewer) { clear();return; }
        if (slot!=viewer) {
            clear();
            auto container=viewer->parentWidget();
            if (!container || container->objectName()!="frameEditPageWidgetsContainer" || container->layout()) return;
            slot=viewer; row=container;
            watch(row);watch(slot);
            for (auto child:row->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly))
                if (nativePane(child) || divider(child)) watch(child);
        }
        if (slot) apply();
    }
    void releasing(QWidget *widget) { if (widget==slot) clear(); }
    void clear() {
        unwatch();
        restorePane();
        slot=nullptr;row=nullptr;
    }
    void abandonForQuit() {
        unwatch();
        slot=nullptr;row=nullptr;pane=nullptr;handle=nullptr;
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        if (applying || settle.isActive()) return false;
        switch (event->type()) {
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::ShowToParent:
        case QEvent::HideToParent:
        case QEvent::ParentChange: settle.start(0); break;
        default: break;
        }
        return false;
    }
private:
    static bool recipient(const QWidget *child) {
        const auto &name=child->objectName();
        return name=="frameEditPageKeyframeEditor" || name=="frameEditPageEditIndex" ||
            name=="frameEditPageMediaPool" || name=="frameEditPageEffectsLibrary" ||
            name=="frameEditPageSoundLibrary" || name=="frameEditPageMetadata";
    }
    static bool divider(const QWidget *child) {
        return child->objectName()=="leftSideBarAnchor_Splitter" ||
            child->objectName()=="leftSideBarVerticalAnchor_Splitter";
    }
    static bool nativePane(const QWidget *child) {
        return recipient(child) || child->objectName()=="frameEditPageInspector" ||
            child->objectName()=="frameEditTimelinesHolder";
    }
    void watch(QWidget *widget) {
        watched.append(widget);
        widget->installEventFilter(this);
    }
    void unwatch() {
        settle.stop();
        for (auto widget:watched) if (widget) widget->removeEventFilter(this);
        watched.clear();
    }
    void restorePane() {
        if (pane && pane->parentWidget()==row && pane->geometry()==expanded) pane->setGeometry(original);
        if (handle && handle->parentWidget()==row) handle->show();
        pane=nullptr;handle=nullptr;
    }
    void apply() {
        QScopedValueRollback<bool> guard(applying,true);
        if (!row || !slot || slot->parentWidget()!=row || !slot->isHidden() || !row->isVisible()) {
            restorePane();return;
        }
        const auto gap=slot->geometry();
        QWidget *neighbor=nullptr;
        QRect native;
        for (auto child:watched) {
            if (!child || child->parentWidget()!=row || !recipient(child) || child->isHidden()) continue;
            const auto rect=child==pane && child->geometry()==expanded ? original : child->geometry();
            const int spacing=gap.left()-rect.right()-1;
            if (rect.top()==gap.top() && rect.height()==gap.height() && spacing>=0 && spacing<=8) {
                neighbor=child;native=rect;break;
            }
        }
        if (!neighbor || !row->rect().contains(gap) || gap.width()<=0) { restorePane();return; }
        for (auto child:watched) {
            if (child && child!=neighbor && child->parentWidget()==row && nativePane(child) &&
                child->isVisible() && child->geometry().intersects(gap)) { restorePane();return; }
        }
        if (pane!=neighbor) restorePane();
        pane=neighbor;original=native;expanded=native;
        expanded.setRight(gap.right());
        const bool changed=pane->geometry()!=expanded;
        if (changed) pane->setGeometry(expanded);
        expanded=pane->geometry();
        if (expanded.right()!=gap.right()) return;
        if (changed) logEvent("workspace.native-viewer-gap.filled",{{"pane",pane->objectName()},
            {"width_before",native.width()},{"width_after",expanded.width()},{"gap_width",gap.width()}});
        for (auto child:watched) {
            if (!child || child->parentWidget()!=row || !divider(child) || child->isHidden()) continue;
            const auto rect=child->geometry();
            if (rect.width()>12 || rect.height()<gap.height()-2 || !rect.intersects(gap.adjusted(-4,0,0,0)) ||
                qAbs(rect.center().x()-gap.left())>5) continue;
            if (handle && handle!=child) continue;
            handle=child;handle->hide();
        }
    }
    QPointer<QWidget> row,slot,pane,handle;
    QList<QPointer<QWidget>> watched;
    QRect original,expanded;
    QTimer settle;
    bool applying=false;
};
}
