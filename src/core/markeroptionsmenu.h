// SPDX-License-Identifier: MIT
#pragma once
#include <QMenu>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWidgetAction>

namespace Unbound {
// Preserve Qt's normal submenu navigation and dismissal for outside clicks and Escape.
class MarkerOptionsMenu : public QMenu {
public:
    static QMenu *add(QMenu &parent,const QString &title) {
        auto *menu=new MarkerOptionsMenu(title,&parent);
        menu->setProperty("unboundOwnMenu",true);
        parent.addMenu(menu);
        return menu;
    }
private:
    using QMenu::QMenu;
    bool apply(QAction *action) {
        if(!action || !action->isEnabled() || action->isSeparator() || action->menu() ||
           qobject_cast<QWidgetAction *>(action))return false;
        action->trigger();
        return true;
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if(event->button()==Qt::LeftButton && apply(actionAt(event->pos())))return;
        QMenu::mouseReleaseEvent(event);
    }
    void keyPressEvent(QKeyEvent *event) override {
        if((event->key()==Qt::Key_Return || event->key()==Qt::Key_Enter ||
            event->key()==Qt::Key_Space) && apply(activeAction()))return;
        QMenu::keyPressEvent(event);
    }
};
}
