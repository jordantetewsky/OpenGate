// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/markertext.h"
#include "../../core/markerbox.h"
#include <QPointer>
#include <QScopedValueRollback>
#include <memory>
#include <QAbstractButton>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextEdit>
#include "nativeeditmarkerprojection.h"
#include <QGraphicsSceneMouseEvent>

namespace Unbound {
// Use Resolve's existing Done action so a text edit follows its ordinary
// marker history. Require a matching original before changing any field.
class NativeMarkerBoxEdit {
public:
    using RulerItems=QHash<qint64,QPointer<QGraphicsObject>>;
    // A scene owns items outside the viewport too. Keep only unambiguous
    // ruler targets from the verified active sequence, never clip children.
    static RulerItems rulerItems(QGraphicsView &view,const QString &timeline) {
        RulerItems result;
        if(!view.scene() || timeline.isEmpty() || timeline!=MacNativeMarkerIdentity::timeline() ||
           NativeEditTiming::sequenceId(&view)!=QUuid(timeline))return result;
        for(auto *item:view.scene()->items()) {
            auto *object=item->toGraphicsObject();
            if(!object || !object->inherits("UiTiMarkerItem") || TimelineClipSelection::container(object))continue;
            const auto marker=MacNativeMarkerIdentity::editMarker(object);
            if(!marker)continue;
            if(result.contains(marker->frame))result[marker->frame]=nullptr;
            else result.insert(marker->frame,object);
        }
        return result;
    }
    static bool request(QGraphicsView &view,QGraphicsObject *item) {
        if(!item || !view.scene() || item->scene()!=view.scene() || !item->isEnabled())return false;
        const auto local=item->boundingRect().center();
        const auto scene=item->mapToScene(local);
        const auto screen=view.viewport()->mapToGlobal(view.mapFromScene(scene));
        QGraphicsSceneMouseEvent event(QEvent::GraphicsSceneMouseDoubleClick);
        event.setWidget(view.viewport());
        event.setButton(Qt::LeftButton);
        event.setButtons(Qt::LeftButton);
        event.setPos(local);
        event.setScenePos(scene);
        event.setScreenPos(screen);
        event.setButtonDownPos(Qt::LeftButton,local);
        event.setButtonDownScenePos(Qt::LeftButton,scene);
        event.setButtonDownScreenPos(Qt::LeftButton,screen);
        return view.scene()->sendEvent(item,&event);
    }
    // An inline commit uses Resolve's ordinary Done handler once. Keep the
    // temporary editor offscreen before Qt creates its native window.
    static void conceal(QWidget &dialog) {
        if(dialog.testAttribute(Qt::WA_DontShowOnScreen))return;
        dialog.setProperty("openGateInlineCommit",true);
        dialog.setAttribute(Qt::WA_DontShowOnScreen,true);
    }
    static void release(QWidget &dialog) {
        if(!dialog.property("openGateInlineCommit").toBool())return;
        dialog.setProperty("openGateInlineCommit",{});
        dialog.setAttribute(Qt::WA_DontShowOnScreen,false);
    }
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
    static bool mirror(QWidget &dialog,MarkerBox &box) {
        auto *name=dialog.findChild<QLineEdit *>("m_MarkerNameValueEdit");
        if(!name)return false;
        auto *notes=notesField(dialog);
        disconnectMirror(dialog);
        const auto draft=box.draft();
        if(draft && (name->text()!=draft->first.name ||
                     (notes && notesValue(notes)!=draft->first.notes)))return false;
        auto *link=new QObject(&dialog);
        link->setObjectName("openGateMarkerTextLink");
        auto writing=std::make_shared<bool>(false);
        auto current=std::make_shared<MarkerText>(draft?draft->first:box.text());
        const auto update=[target=QPointer<MarkerBox>(&box),name=QPointer<QLineEdit>(name),
                           notes=QPointer<QWidget>(notes),writing,current]{
            if(!target || !name || *writing)return;
            QScopedValueRollback<bool> guard(*writing,true);
            current->name=name->text();
            if(notes)current->notes=notesValue(notes);
            target->mirrorText(current->name,notes?std::optional<QString>(current->notes):std::nullopt);
        };
        QObject::connect(name,&QLineEdit::textChanged,link,update);
        if(auto *rich=qobject_cast<QTextEdit *>(notes))QObject::connect(rich,&QTextEdit::textChanged,link,update);
        if(auto *plain=qobject_cast<QPlainTextEdit *>(notes))QObject::connect(plain,&QPlainTextEdit::textChanged,link,update);
        if(auto *line=qobject_cast<QLineEdit *>(notes))QObject::connect(line,&QLineEdit::textChanged,link,update);
        QObject::connect(link,&QObject::destroyed,&box,[&box]{
            box.endMirror();
            if(box.draft())box.finishEdit(false);
        });
        box.beginMirror(&dialog);
        if(!draft)return true;

        box.draftChanged=[window=QPointer<QWidget>(&dialog),writing,current](const MarkerText &next){
            if(!window || *writing)return;
            QScopedValueRollback<bool> guard(*writing,true);
            if(synchronize(*window,*current,next))*current=next;
        };
        box.editingFinished=[window=QPointer<QWidget>(&dialog),target=QPointer<MarkerBox>(&box),
                             guard=QPointer<QObject>(link),current](bool save){
            if(!window || !target || !guard)return;
            auto *done=doneButton(*window);
            if(!save)window->close();
            else if(done && done->isEnabled() && current->name==target->text().name &&
                    current->notes==target->text().notes)done->click();
        };
        if(!(draft->first==draft->second))box.draftChanged(draft->second);
        return true;
    }
    static void disconnectMirror(QWidget &dialog) {
        if(auto *link=dialog.findChild<QObject *>("openGateMarkerTextLink"))delete link;
    }
};
}
