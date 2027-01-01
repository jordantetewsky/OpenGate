// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QHash>
#include <QSet>
#include <QEvent>
#include <QVariant>
#include <QTabWidget>
#include <QTabBar>
#include <QStackedWidget>
namespace Unbound {
// Only the on-screen portion of child chrome/content can receive a drop.
inline QRect dockVisibleBounds(QWidget *widget) {
    if (!widget || !widget->isVisible()) return {};
    QRect bounds(widget->mapToGlobal(QPoint()),widget->size());
    for (auto parent=widget->parentWidget();parent;parent=parent->parentWidget()) {
        bounds=bounds.intersected(QRect(parent->mapToGlobal(QPoint()),parent->size()));
        if (parent->isWindow()) break;
    }
    return bounds;
}
// Header owners register their existing widget; no guessed title height or copy.
inline void registerDockTitle(QWidget *surface, QWidget *title) {
    surface->setProperty("openGateDockTitle", QVariant::fromValue(QPointer<QWidget>(title)));
}
inline QRect dockTitleBounds(QWidget *surface) {
    if (!surface) return {};
    auto stack=qobject_cast<QStackedWidget *>(surface->parentWidget());
    auto tabs=qobject_cast<QTabWidget *>(surface);
    if (!tabs && stack) tabs=qobject_cast<QTabWidget *>(stack->parentWidget());
    if (tabs && (tabs==surface || tabs->currentWidget()==surface) && tabs->tabBar()->isVisible())
        return dockVisibleBounds(tabs->tabBar());
    auto title=surface->property("openGateDockTitle").value<QPointer<QWidget>>();
    if (title && title->window()==surface->window() && title->isVisible()) return dockVisibleBounds(title);
    if (surface->isWindow()) {
        const auto frame=surface->frameGeometry();
        const int bottom=surface->mapToGlobal(QPoint(0,surface->contentsMargins().top())).y();
        return QRect(frame.left(),frame.top(),frame.width(),qMax(0,bottom-frame.top()));
    }
    return {};
}

// Only geometry survives between pointer samples. Membership, hit testing
// and window order are evaluated against the current pointer on every move.
class DockGeometry {
public:
    QRect frame(QWidget *widget) {return bounds(widget,frames,dockVisibleBounds);}
    QRect title(QWidget *widget) {return bounds(widget,titles,dockTitleBounds);}
    void clear() {frames.clear();titles.clear();windows.clear();}
    void observe(QObject *object,QEvent::Type type) {
        if(windows.isEmpty() || !object->isWidgetType())return;
        switch(type) {
        case QEvent::Move: case QEvent::Resize: case QEvent::Show: case QEvent::Hide:
        case QEvent::LayoutRequest: case QEvent::DynamicPropertyChange: case QEvent::StyleChange:
        case QEvent::ContentsRectChange: case QEvent::WindowStateChange:
            if(windows.contains(static_cast<QWidget *>(object)->window()))clear();
            break;
        case QEvent::ParentChange: case QEvent::Destroy: case QEvent::WinIdChange:
            clear();
            break;
        default: break;
        }
    }
private:
    QHash<QWidget *,QRect> frames,titles;
    QSet<QWidget *> windows;
    QRect bounds(QWidget *widget,QHash<QWidget *,QRect> &cache,QRect (*measure)(QWidget *)) {
        auto it=cache.constFind(widget);
        if(it!=cache.cend())return it.value();
        windows.insert(widget->window());
        const auto value=measure(widget);
        cache.insert(widget,value);
        return value;
    }
};
}
