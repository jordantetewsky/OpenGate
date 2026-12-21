// SPDX-License-Identifier: MIT
#pragma once
#include <QWidget>
class UiKeyboardLayout : public QWidget {
    Q_OBJECT
public:
    using QWidget::QWidget;
    void selectKey(int key,int modifiers){emit KeySelectionChanged(key,modifiers);}
signals:
    void KeySelectionChanged(int shortcut,int modifiers);
};
class UiActionsEditorCommandsWidgetImp : public QWidget {
    Q_OBJECT
public:
    using QWidget::QWidget;
};
