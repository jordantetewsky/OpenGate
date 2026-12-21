// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include <QAbstractButton>
#include <QDialog>
#include <QLayout>
#include <QMetaMethod>
#include <QTimer>

namespace Unbound {
// Bounded native editor discovery for the new keyboard layer. Captures only
// relevant layout geometry and method signatures, without editing the native
// keyboard, reading user key assignments or capturing project content.
class KeyboardDoubleTapLayoutProbe {
public:
    static void schedule(QDialog *editor) {
        if(!editor)return;
        QTimer::singleShot(0,editor,[editor]{capture(editor);});
    }
private:
    static void capture(QDialog *editor) {
        QJsonArray widgets;
        for(auto *widget:editor->findChildren<QWidget *>()) {
            if(!widget->inherits("UiKeyboardLayout") && !widget->inherits("UiKeyboardModifierButton") &&
               !widget->inherits("UiActionsEditorKeyInfoWidgetImp") && widget->objectName()!="frameKeyboardKeyInfo")continue;
            if(widgets.size()>=20)break;
            auto *parent=widget->parentWidget();auto *layout=parent?parent->layout():nullptr;
            QJsonArray signals;
            const auto *meta=widget->metaObject();
            for(int i=meta->methodOffset();i<meta->methodCount() && signals.size()<40;++i) {
                const auto method=meta->method(i);
                if(method.methodType()==QMetaMethod::Signal)signals.append(QString::fromLatin1(method.methodSignature()));
            }
            const auto rectangle=widget->geometry();QJsonObject info{{"class",QString::fromLatin1(meta->className())},{"object",widget->objectName()},
                {"parent_class",parent?QString::fromLatin1(parent->metaObject()->className()):QString()},
                {"parent_layout",layout?QString::fromLatin1(layout->metaObject()->className()):QString()},
                {"geometry",QJsonArray{rectangle.x(),rectangle.y(),rectangle.width(),rectangle.height()}},{"signals",signals}};
            if(auto *button=qobject_cast<QAbstractButton *>(widget))info["modifier_button"]=true;
            widgets.append(info);
        }
        logEvent("keyboard.double-tap.layout-probe",{{"widgets",widgets},{"writes",false}});
    }
};
}
