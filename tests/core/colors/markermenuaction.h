// SPDX-License-Identifier: MIT
#pragma once
#include <QAction>

// The native dispatcher checks the Qt meta-object, not translated menu text.
class UiMenuItemAction : public QAction {
    Q_OBJECT
public:
    using QAction::QAction;
};
