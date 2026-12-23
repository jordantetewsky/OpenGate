// SPDX-License-Identifier: MIT
#pragma once
#include <QEvent>
#include <QLayout>
#include <QPointer>
#include <QScopedValueRollback>
#include <QWidget>

namespace Unbound {
// Keeps the existing native keyboard and its preset toolbar centered together.
// Native controls, ownership, and the expandable command area stay in Resolve's layout.
class KeyboardCustomizationHeader : public QObject {
public:
    static void install(QWidget *editor,QWidget *keyboard) {
        if(!editor || !keyboard || editor->findChild<QObject *>("openGateKeyboardCustomizationHeader"))return;
        auto *header=editor->findChild<QWidget *>("frameTopToolBar");
        if(header && (!header->findChild<QWidget *>("btnPresetSelectionButton") ||
                      !header->findChild<QWidget *>("btnKeyboardMappingOptions")))header=nullptr;
        auto *owner=new KeyboardCustomizationHeader(editor,keyboard,header);
        owner->align();
    }
    static void settle(QWidget *editor) {
        if(!editor)return;
        for(auto *child:editor->findChildren<QObject *>("openGateKeyboardCustomizationHeader",Qt::FindDirectChildrenOnly))
            static_cast<KeyboardCustomizationHeader *>(child)->align();
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        if(event->type()==QEvent::Resize || event->type()==QEvent::Show || event->type()==QEvent::FontChange)align();
        return false;
    }
private:
    QPointer<QWidget> keyboard,header;
    bool aligning=false;
    KeyboardCustomizationHeader(QWidget *editor,QWidget *keyboard,QWidget *header)
        :QObject(editor),keyboard(keyboard),header(header) {
        setObjectName("openGateKeyboardCustomizationHeader");
        keyboard->installEventFilter(this);editor->installEventFilter(this);
    }
    void align() {
        if(aligning || !keyboard || !keyboard->parentWidget())return;
        QScopedValueRollback<bool> guard(aligning,true);
        auto *row=keyboard->parentWidget()->layout();
        if(!row || row->indexOf(keyboard)<0)return;
        if(row->itemAt(row->indexOf(keyboard))->alignment()!=Qt::AlignHCenter)row->setAlignment(keyboard,Qt::AlignHCenter);
        const int cap=qMax(keyboard->minimumSizeHint().width(),qRound(keyboard->height()*5.0));
        if(cap>0 && keyboard->maximumWidth()!=cap)keyboard->setMaximumWidth(cap);
        if(!header || !header->parentWidget())return;
        auto *headerLayout=header->parentWidget()->layout();
        if(!headerLayout || headerLayout->indexOf(header)<0)return;
        if(headerLayout->itemAt(headerLayout->indexOf(header))->alignment()!=Qt::AlignHCenter)headerLayout->setAlignment(header,Qt::AlignHCenter);
        // Both widgets use the native keyboard's bounded diagram width. A
        // fixed header width prevents the native preset row's short size hint
        // from collapsing the title and preset controls into its center.
        const int headerWidth=qMax(header->minimumSizeHint().width(),qMin(keyboard->width(),cap));
        if(headerWidth>0 && (header->minimumWidth()!=headerWidth || header->maximumWidth()!=headerWidth))header->setFixedWidth(headerWidth);
    }
};
}
