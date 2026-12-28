// SPDX-License-Identifier: MIT
#pragma once
#include <QAction>
#include <QMenu>
#include <QMetaMethod>
#include <QShortcutEvent>
#if defined(Q_OS_MAC) && QT_VERSION == QT_VERSION_CHECK(5,15,2) && __has_include(<QtCore/private/qobject_p.h>)
#include <QtCore/private/qobject_p.h>
#include <qpa/qplatformmenu.h>
#endif

namespace Unbound {
// Cocoa posts both hover and activation to the original QAction. Only the
// platform item's activated signal may start an edit. Match the live menu
// item by Qt's QAction tag before inspecting the sender.
class NativeEditMenuTrigger {
public:
    static QAction *action(QObject *receiver,QEvent *event) {
        if(event->type()!=QEvent::Shortcut && event->type()!=QEvent::MetaCall)return nullptr;
        auto *action=qobject_cast<QAction *>(receiver);
        if(!action || !action->isEnabled() || action->signalsBlocked())return nullptr;
        const auto id=action->objectName();
        if(id!="editPaste" && id!="editDelete" && id!="editBackspace" && id!="editCut" && id!="editRippleCut")
            return nullptr;
        if(event->type()==QEvent::Shortcut)
            return static_cast<QShortcutEvent *>(event)->isAmbiguous()?nullptr:action;
#if defined(Q_OS_MAC) && QT_VERSION == QT_VERSION_CHECK(5,15,2) && __has_include(<QtCore/private/qobject_p.h>)
        if(qstrcmp(qVersion(),QT_VERSION_STR)!=0)return nullptr;
        const auto *call=dynamic_cast<const QAbstractMetaCallEvent *>(event);
        if(!call)return nullptr;
        for(auto *widget:action->associatedWidgets()) {
            auto *menu=qobject_cast<QMenu *>(widget);
            if(!menu || !menu->actions().contains(action) || !menu->platformMenu())continue;
            const auto *item=menu->platformMenu()->menuItemForTag(quintptr(action));
            if(item && item==call->sender() && activated(*item->metaObject(),call->signalId()))return action;
        }
#endif
        return nullptr;
    }
    static bool activated(const QMetaObject &meta,int signal) {
        for(int i=0;i<meta.methodCount();++i) {
            const auto method=meta.method(i);
            if(method.methodType()==QMetaMethod::Signal && signal--==0)
                return method.methodSignature()=="activated()";
        }
        return false;
    }
};
}
