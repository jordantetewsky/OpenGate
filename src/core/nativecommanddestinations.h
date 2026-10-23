// SPDX-License-Identifier: MIT
#pragma once
#include <QActionEvent>
#include <QApplication>
#include <QMenu>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <functional>
#include "nativeeditmenutarget.h"
#include "diagnostics.h"
namespace Unbound {
// Navigation reveals an existing destination. Resolve remains the sole owner
// of command execution, shortcuts and selection; processing commands have no
// destination here (in particular, Stabilize never opens Inspector).
class NativeCommandDestinations : public QObject {
public:
    explicit NativeCommandDestinations(QObject *owner):QObject(owner) {
        qApp->installEventFilter(this);
        QTimer::singleShot(0,this,[this] {
            for(auto widget:QApplication::allWidgets())for(auto action:widget->actions())observe(action);
        });
    }
    ~NativeCommandDestinations() override {if(qApp)qApp->removeEventFilter(this);}
    std::function<bool()> managed;
    std::function<void(const QString &)> reveal;
    static QString destination(QAction *action) {
        if(!action || action->menu())return {};
        const auto name=action->objectName();
        if(name.startsWith("unbound") || name.startsWith("openGate") || name.startsWith("workspaceWIPlugins_"))return {};
        for(auto object=action->parent();object;object=object->parent())
            if(object->property("unboundOwnMenu").toBool())return {};
        if(name=="timelineMatchFrame" || name=="clipMatchFrameToSourceClip")return QStringLiteral("widgetEditSourcePlayer");
        if(name=="clipFindClipInMediaPool" || name=="MediaPool.clipFindClipInMediaPool")return QStringLiteral("frameEditPageMediaPool");
        const QList<QPair<QString,QString>> labels{
            {"Find in Media Pool","frameEditPageMediaPool"},
            {"Match Frame","widgetEditSourcePlayer"},
            {"Reverse Match Frame","frameConformTimelines"}};
        for(const auto &entry:labels)if(nativeEditActionLabel(action,entry.first))return entry.second;
        // Resolve context menus can use unnamed, custom-painted QWidgetActions.
        // Read only the activated row's existing semantic/painted command text.
        if(qobject_cast<QWidgetAction *>(action) && action->text().isEmpty())
            for(const auto &entry:labels)if(nativeEditActionLabel(action,entry.first,true))return entry.second;
        return {};
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::ActionAdded)observe(static_cast<QActionEvent *>(event)->action());
        if(event->type()==QEvent::Show)if(auto menu=qobject_cast<QMenu *>(object))for(auto action:menu->actions())observe(action);
        return false;
    }
private:
    QSet<QAction *> observed;
    void observe(QAction *action) {
        if(!action || observed.contains(action))return;
        observed.insert(action);
        connect(action,&QObject::destroyed,this,[this,action]{observed.remove(action);});
        connect(action,&QAction::triggered,this,[this,action] {
            if(!managed || !managed() || !action->isEnabled())return;
            const auto panel=destination(action);if(panel.isEmpty())return;
            const auto command=action->objectName();
            // Let the native command finish and its menu tracking close. Never
            // trigger it again: only presentation is reconciled on the next turn.
            QTimer::singleShot(0,this,[this,panel,command] {
                if(!managed || !managed() || !reveal)return;
                reveal(panel);
                logEvent("command.destination.reveal",{{"command",command},{"panel",panel},{"native_replayed",false}});
            });
        });
    }
};
}
