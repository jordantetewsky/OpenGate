// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QVariant>
#include <QTabWidget>
#include <QTabBar>
#include <QStackedWidget>
namespace Unbound {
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
        return QRect(tabs->tabBar()->mapToGlobal(QPoint()),tabs->tabBar()->size());
    auto title=surface->property("openGateDockTitle").value<QPointer<QWidget>>();
    if (title && title->isVisible()) return QRect(title->mapToGlobal(QPoint()),title->size());
    if (surface->isWindow()) {
        const auto frame=surface->frameGeometry();
        const int bottom=surface->mapToGlobal(QPoint(0,surface->contentsMargins().top())).y();
        return QRect(frame.left(),frame.top(),frame.width(),qMax(0,bottom-frame.top()));
    }
    return {};
}
}
