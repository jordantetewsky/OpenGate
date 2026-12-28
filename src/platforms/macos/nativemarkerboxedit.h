// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/markertext.h"
#include "../../core/markerbox.h"
#include <QPointer>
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
    static QAbstractButton *doneButton(QWidget &dialog) {
        auto *footer=dialog.findChild<QWidget *>("framePopupBtns");
        if(!footer)return nullptr;
        return footer->findChild<QAbstractButton *>("btnDone");
    }
    static bool apply(QWidget &dialog,const MarkerText &before,const MarkerText &next) {
        auto *done=doneButton(dialog);
        if(!done || !done->isEnabled() || !synchronize(dialog,before,next))return false;
        done->click();
        return true;
    }
    // The named native note control wins over supplementary text editors.
    // When a version lacks a named field accept only one editable candidate.
    static QWidget *notesField(QWidget &dialog) {
        QWidget *candidate=nullptr;
        bool ambiguous=false;
        for(auto *widget:dialog.findChildren<QWidget *>()) {
            const auto rich=qobject_cast<QTextEdit *>(widget);
            const auto plain=qobject_cast<QPlainTextEdit *>(widget);
            const auto line=qobject_cast<QLineEdit *>(widget);
            const bool named=widget->objectName().contains("note",Qt::CaseInsensitive);
            if(!rich && !plain && !(line && named))continue;
            if(!widget->isEnabled() || widget->property("readOnly").toBool())continue;
            if(named)return widget;
            if(candidate)ambiguous=true;
            candidate=widget;
        }
        return ambiguous?nullptr:candidate;
    }
    static QString notesValue(QWidget *field) {
        if(auto *rich=qobject_cast<QTextEdit *>(field))return rich->toPlainText();
        if(auto *plain=qobject_cast<QPlainTextEdit *>(field))return plain->toPlainText();
        if(auto *line=qobject_cast<QLineEdit *>(field))return line->text();
        return {};
    }
    static bool synchronize(QWidget &dialog,const MarkerText &before,const MarkerText &next) {
        auto *name=dialog.findChild<QLineEdit *>("m_MarkerNameValueEdit");
        if(!name || name->text()!=before.name || next.name.size()>name->maxLength())return false;
        auto *notes=notesField(dialog);
        if(before.notes!=next.notes) {
            if(!notes || notesValue(notes)!=before.notes)return false;
            if(auto *line=qobject_cast<QLineEdit *>(notes)) {
                if(next.notes.contains('\n') || next.notes.size()>line->maxLength())return false;
                line->selectAll();
                line->insert(next.notes);
            } else if(auto *rich=qobject_cast<QTextEdit *>(notes))rich->setPlainText(next.notes);
            else if(auto *plain=qobject_cast<QPlainTextEdit *>(notes))plain->setPlainText(next.notes);
        }
        if(before.name!=next.name) {
            name->selectAll();
            name->insert(next.name);
        }
        return name->text()==next.name && (before.notes==next.notes || notesValue(notes)==next.notes);
    }
    static void mirror(QWidget &dialog,MarkerBox &box) {
        auto *name=dialog.findChild<QLineEdit *>("m_MarkerNameValueEdit");
        if(!name)return;
        auto *notes=notesField(dialog);
        disconnectMirror(dialog);
        auto *link=new QObject(&dialog);
        link->setObjectName("openGateMarkerTextLink");
        const auto update=[target=QPointer<MarkerBox>(&box),name=QPointer<QLineEdit>(name),
                           notes=QPointer<QWidget>(notes)]{
            if(target && name)target->mirrorText(name->text(),notes?std::optional<QString>(notesValue(notes)):std::nullopt);
        };
        QObject::connect(name,&QLineEdit::textChanged,link,update);
        if(auto *rich=qobject_cast<QTextEdit *>(notes))QObject::connect(rich,&QTextEdit::textChanged,link,update);
        if(auto *plain=qobject_cast<QPlainTextEdit *>(notes))QObject::connect(plain,&QPlainTextEdit::textChanged,link,update);
        if(auto *line=qobject_cast<QLineEdit *>(notes))QObject::connect(line,&QLineEdit::textChanged,link,update);
        QObject::connect(link,&QObject::destroyed,&box,[&box]{box.endMirror();});
        box.beginMirror();
    }
    static void disconnectMirror(QWidget &dialog) {
        if(auto *link=dialog.findChild<QObject *>("openGateMarkerTextLink"))delete link;
    }
};
}
