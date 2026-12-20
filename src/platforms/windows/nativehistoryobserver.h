// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativecommandactivity.h"
#include <QAction>
#include <QActionEvent>
#include <QApplication>
#include <QSet>
#include <QTimer>
#include <QWidget>

namespace Unbound {
// Translate the Resolve history menu's completion into the existing view
// refresh event. The observer keeps native actions, shortcuts and ownership.
class WindowsNativeHistoryObserver final : public QObject {
  public:
    explicit WindowsNativeHistoryObserver(QObject *parent) : QObject(parent) {
        qApp->installEventFilter(this);
        for (auto window : QApplication::topLevelWidgets()) observeWindow(window);
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::ActionAdded) {
            for (auto widget = qobject_cast<QWidget *>(object); widget; widget = widget->parentWidget()) {
                if (widget->objectName() != "UiMainWindow") continue;
                observe(static_cast<QActionEvent *>(event)->action());
                break;
            }
        } else if (event->type() == QEvent::Show) {
            if (auto window = qobject_cast<QWidget *>(object); window && window->isWindow())
                observeWindow(window);
        }
        return false;
    }

  private:
    QSet<QAction *> observed;
    bool pending = false;

    void observeWindow(QWidget *window) {
        if (window->objectName() != "UiMainWindow") return;
        for (auto action : window->findChildren<QAction *>()) observe(action);
    }

    void observe(QAction *action) {
        if (!action || (action->objectName() != "editUndo" && action->objectName() != "editRedo") ||
            observed.contains(action)) return;
        observed.insert(action);
        connect(action, &QObject::destroyed, this, [this, action] { observed.remove(action); });
        connect(action, &QAction::triggered, this, [this] {
            if (pending) return;
            pending = true;
            QTimer::singleShot(0, this, [this] {
                pending = false;
                if (auto activity = NativeCommandActivity::existing())
                    activity->completed(QStringLiteral("native-history"));
            });
        });
    }
};
} // namespace Unbound
