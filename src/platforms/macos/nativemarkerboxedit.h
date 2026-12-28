// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/markertext.h"
#include <QAbstractButton>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextEdit>

namespace Unbound {
// Use Resolve's existing Done action so a text edit follows its ordinary
// marker history. Require a matching original before changing any field.
class NativeMarkerBoxEdit {
public:
    static QStringList timing(QWidget &dialog) {
        QStringList values;
        const QRegularExpression pattern("^\\d{1,3}:\\d{2}:\\d{2}[:;]\\d{2,3}$");
        for(auto *field:dialog.findChildren<QLineEdit *>()) {
            if(field->objectName()=="m_MarkerNameValueEdit")continue;
            if(pattern.match(field->text()).hasMatch())values.append(field->text());
        }
        return values.size()==2?values:QStringList{};
    }
    static bool apply(QWidget &dialog,const MarkerText &before,const MarkerText &next) {
        auto *footer=dialog.findChild<QWidget *>("framePopupBtns");
        if(!footer)return false;
        auto *remove=footer->findChild<QAbstractButton *>("m_DeleteButton");
        if(!remove)return false;
        QAbstractButton *done=nullptr;
        for(auto *button:footer->findChildren<QAbstractButton *>()) {
            if(button==remove || button->geometry().left()<=remove->geometry().right())continue;
            if(done)return false;
            done=button;
        }
        if(!done || !done->isEnabled() || !synchronize(dialog,before,next))return false;
        done->click();
        return true;
    }
    static bool synchronize(QWidget &dialog,const MarkerText &before,const MarkerText &next) {
        auto *name=dialog.findChild<QLineEdit *>("m_MarkerNameValueEdit");
        if(!name || name->text()!=before.name || next.name.size()>name->maxLength())return false;
        const auto rich=dialog.findChildren<QTextEdit *>();
        const auto plain=dialog.findChildren<QPlainTextEdit *>();
        if(before.notes!=next.notes) {
            if(rich.size()+plain.size()!=1)return false;
            if(!rich.isEmpty()) {
                if(rich.first()->isReadOnly() || rich.first()->toPlainText()!=before.notes)return false;
                rich.first()->setPlainText(next.notes);
            } else {
                if(plain.first()->isReadOnly() || plain.first()->toPlainText()!=before.notes)return false;
                plain.first()->setPlainText(next.notes);
            }
        }
        if(before.name!=next.name) {
            name->selectAll();
            name->insert(next.name);
        }
        return true;
    }
};
}
