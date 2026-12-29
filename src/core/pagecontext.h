// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QPointer>
#include <QWidget>
#include "workspacepages.h"
namespace Unbound {
inline QWidget *resolveMainWindow()
{
    // topLevelWidgets walks the application's entire widget registry. A
    // project can have thousands of widgets even with one visible window.
    static QPointer<QWidget> main;
    if (main && main->isWindow() && main->objectName() == "UiMainWindow") return main;
    main.clear();
    for (auto window : QApplication::topLevelWidgets())
        if (window->objectName() == "UiMainWindow") {
            main = window;
            return window;
        }
    return nullptr;
}
inline QString currentWorkspacePage(QWidget *main)
{
    if (!main) return {};
    static const QPair<const char *,const char *> pages[] = {
        {"WStackPage_Browse","media"}, {"WStackPage_FirstCut","cut"}, {"WStackPage_Conform","edit"},
        {"WStackPage_Fusion","fusion"}, {"WStackPage_Color","color"}, {"WStackPage_Audio","fairlight"},
        {"WStackPage_Deliver","deliver"}, {"WStackPage_Photo","photo"}};
    // Recheck visibility every time. Only cache the widget lookup, never
    // the active page or an absent page that may still be created later.
    static QPointer<QWidget> active;
    static QString name, id;
    if (active && active->isVisible() && active->objectName() == name && main->isAncestorOf(active))
        return id;
    for (const auto &page : pages) {
        const auto key = QString::fromLatin1(page.first);
        auto widget = main->findChild<QWidget *>(key);
        if (widget && widget->isVisible()) {
            active = widget;
            name = key;
            id = QString::fromLatin1(page.second);
            return id;
        }
    }
    return {};
}
}
