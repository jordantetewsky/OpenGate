// SPDX-License-Identifier: MIT
#pragma once
#include <QMenuBar>
#include <QPointer>
#include <QTimer>
#include <functional>

namespace Unbound {
// Resolve can own submenu objects separately from the window and rebuild
// their actions. Discover the menu through its visible parent action.
class PairedPageMenus : public QObject {
public:
    std::function<void(QMenu &,QAction *,bool)> insert;
    std::function<void(QAction *)> nativeVisibility;
    std::function<void(QMenu &)> visibilityMenu;
    void attach(QWidget *window) {
        if(root==window)return;
        root=window;
        refresh();
    }
    void detach() {
        root=nullptr;
        show=nullptr;
        change=nullptr;
    }
    void changed(QObject *object,QEvent::Type type) {
        if(!root || pending)return;
        if(type!=QEvent::ActionAdded && type!=QEvent::ActionRemoved &&
           type!=QEvent::ActionChanged && type!=QEvent::Show)return;
        auto *menu=qobject_cast<QMenu *>(object);
        if(!menu && !qobject_cast<QMenuBar *>(object))return;
        if(menu && menu!=show && menu!=change && !isPageMenu(menuName(*menu,menu->title())) &&
           label(menu->title())!="Workspace" && menu->objectName()!="workspace")return;
        pending=true;
        QTimer::singleShot(0,this,[this]{pending=false;refresh();});
    }
private:
    QPointer<QWidget> root;
    QPointer<QMenu> show,change;
    bool pending=false;
    static QString label(QString text) {
        return text.remove('&').section('\t',0,0).trimmed();
    }
    static bool isPageMenu(const QString &name) {
        return name=="Show Page" || name=="Switch to Page";
    }
    static QString menuName(const QMenu &menu,const QString &title) {
        if(menu.objectName()=="workspaceShowPage" || menu.menuAction()->objectName()=="workspaceShowPage")
            return "Show Page";
        return label(title);
    }
    void refresh() {
        if(!root || !insert)return;
        for(auto *bar:root->findChildren<QMenuBar *>()) {
            for(auto *action:bar->actions()) {
                if(!action->menu() || (label(action->text())!="Workspace" && action->menu()->objectName()!="workspace"))continue;
                for(auto *child:action->menu()->actions()) {
                    if(child->menu())bind(child->menu(),menuName(*child->menu(),child->text()));
                }
            }
        }
        if(!show || !change)for(auto *menu:root->findChildren<QMenu *>())bind(menu,menuName(*menu,menu->title()));
    }
    void bind(QMenu *menu,const QString &name) {
        if(!isPageMenu(name))return;
        const bool visibility=name=="Show Page";
        auto &known=visibility?show:change;
        if(known!=menu) {
            if(known)disconnect(known,nullptr,this,nullptr);
            known=menu;
            connect(menu,&QMenu::aboutToShow,this,[this,menu,visibility]{
                if(root)populate(*menu,visibility);
            });
        }
        populate(*menu,visibility);
    }
    void populate(QMenu &menu,bool visibility) {
        if(visibility && visibilityMenu)visibilityMenu(menu);
        const auto actions=menu.actions();
        for(int i=0;i<actions.size();++i) {
            if(label(actions[i]->text())!="Edit" && !(visibility && actions[i]->objectName()=="workspaceShowPageEdit"))continue;
            if(visibility && nativeVisibility)nativeVisibility(actions[i]);
            insert(menu,actions.value(i+1),visibility);
            return;
        }
    }
};
}
