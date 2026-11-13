// SPDX-License-Identifier: MIT
#pragma once
#include <QDialog>
#include <QEvent>
#include <QTreeView>

namespace Unbound {
// Keeps Qt application shortcuts from taking a key before the embedded native
// command tree's shortcut recorder sees it. The native delegate owns KeyPress,
// selection, removal, conflicts and persistence; none are replaced here.
class NativeKeyboardInputGuard : public QObject {
public:
    static void install(QDialog *editor) {
        if(!editor)return;
        if(auto tree=editor->findChild<QTreeView *>("treeViewActionsList"))
            new NativeKeyboardInputGuard(tree);
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==tree && event->type()==QEvent::ShortcutOverride &&
           tree->hasFocus() && tree->isEnabled() && tree->isVisible()) {
            event->accept();
            return true;
        }
        return false;
    }
private:
    explicit NativeKeyboardInputGuard(QTreeView *tree):QObject(tree),tree(tree) {
        tree->installEventFilter(this);
    }
    QTreeView *tree;
};
}
