// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include <QMouseEvent>
#include <QPointer>
#include <QPersistentModelIndex>
#include <QTreeView>

namespace Unbound {
// Capture only while the contextual cell is active. The tree paints the
// shortcut like any other command and the preset draft owns its value.
class GestureSpeedKeyEditor : public QObject {
public:
    GestureSpeedKeyEditor(QObject *parent,KeyboardLayerDraft &draft,std::function<QString()> preset,
                          std::function<void()> changed)
        :QObject(parent),draft(draft),preset(std::move(preset)),changed(std::move(changed)) {}
    void present(QTreeView *results,const QModelIndex &row) {
        if(!row.isValid())return;
        const auto next=row.sibling(row.row(),1);
        if(!next.isValid())return;
        if(view!=results) {
            view=results;
            view->installEventFilter(this);
            view->viewport()->installEventFilter(this);
        }
        if(cell!=next || name!=preset())capturing=false;
        cell=next;
        name=preset();
        render();
    }
    void cancel() {
        if(!capturing)return;
        capturing=false;
        render();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(!view || !cell.isValid())return false;
        const auto type=event->type();
        if(object==view->viewport() && type==QEvent::MouseButtonPress) {
            const auto *mouse=static_cast<QMouseEvent *>(event);
            if(mouse->button()!=Qt::LeftButton || view->indexAt(mouse->pos())!=cell || name.isEmpty()) {
                cancel();
                return false;
            }
            view->setFocus(Qt::MouseFocusReason);
            capturing=true;
            render();
            return true;
        }
        if(!capturing || object!=view)return false;
        if(type==QEvent::FocusOut || type==QEvent::Hide || name!=preset()) {
            cancel();
            return false;
        }
        if(type==QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        if(type!=QEvent::KeyPress)return false;
        const auto *key=static_cast<QKeyEvent *>(event);
        const auto code=key->key();
        if(code==Qt::Key_Escape){cancel();return true;}
        const bool clear=key->modifiers()==Qt::NoModifier && (code==Qt::Key_Delete || code==Qt::Key_Backspace);
        const QKeySequence sequence=clear?QKeySequence{}:QKeySequence(code|int(key->modifiers()));
        if(!GestureSpeedShortcut::valid(sequence) || key->isAutoRepeat())return true;
        auto &entry=draft.entry(name);
        const bool modified=entry.speedKey!=sequence;
        entry.speedKey=sequence;
        cancel();
        if(modified)changed();
        return true;
    }
private:
    KeyboardLayerDraft &draft;
    std::function<QString()> preset;
    std::function<void()> changed;
    QString name;
    QPointer<QTreeView> view;
    QPersistentModelIndex cell;
    bool capturing=false;
    void render() {
        if(!cell.isValid())return;
        const auto text=capturing?tr("Press shortcut"):name.isEmpty()?QString{}:
            draft.entry(name).speedKey.toString(QKeySequence::NativeText);
        if(view && view->model()==cell.model() && cell.data().toString()!=text)view->model()->setData(cell,text);
    }
};
}
