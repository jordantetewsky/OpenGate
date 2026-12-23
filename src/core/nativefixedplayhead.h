// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmenutarget.h"
#include <QApplication>
#include <QPointer>
#include <QSet>
namespace Unbound {
// Prepares the actual native Edit timeline options action without displaying its menu.
inline QAction *nativeFixedPlayheadAction(QWidget *page=nullptr) {
    // Native UiMenuButton prepares its menu through this signal before
    // displaying it. Invoke only that preparation phase: no click, popup,
    // timeline focus, native key mapping or visible-panel prerequisite.
    QList<QPointer<QWidget>> buttons,editButtons;
    for(auto widget:QApplication::allWidgets())
        if(widget->objectName()=="btnEditToolbarPreferences") {
            buttons.append(widget);
            // Page and timeline ownership survive hiding and reparenting
            // into a floating group; visibility/focus must not pick a mode.
            for(auto parent=widget->parentWidget();parent;parent=parent->parentWidget())
                if(parent==(page) || parent->objectName()=="frameConformTimelines") {
                    editButtons.append(widget);break;
                }
        }
    if(!editButtons.isEmpty())buttons=editButtons;
    if(buttons.size()>1)return nullptr;
    if(buttons.size()==1 && buttons.front()) {
        auto button=buttons.front();
        if(button->metaObject()->indexOfSignal("MenuAboutToShow()")>=0)
            QMetaObject::invokeMethod(button,"MenuAboutToShow",Qt::DirectConnection);
    }
    QSet<QAction *> matches;
    // Prefer the native Timeline Options row that owns the actual setting.
    // A different View action's Qt checked flag changed without the
    // custom-painted popup's mode changing; it is not acceptance evidence.
    for(auto widget:QApplication::allWidgets())if(auto menu=qobject_cast<QMenu *>(widget)) {
        if(!nativeTimelineOptionsMenu(menu))continue;
        if(!editButtons.isEmpty() && menu->parentWidget()!=buttons.front())continue;
        for(auto action:menu->actions())if(nativeEditActionLabel(action,"Fixed Playhead",true))matches.insert(action);
    }
    if (matches.size()!=1 || !(*matches.begin())->isEnabled()) return nullptr;
    return *matches.begin();
}
}
