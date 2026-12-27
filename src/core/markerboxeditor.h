// SPDX-License-Identifier: MIT
#pragma once
#include "markertext.h"
#include <QKeyEvent>
#include <QLineEdit>
#include <QTextEdit>
#include <QVBoxLayout>
#include <functional>

namespace Unbound {
// A draft lives only while editing. The native marker adapter owns commit.
class MarkerBoxEditor final : public QWidget {
public:
    explicit MarkerBoxEditor(QWidget *parent):QWidget(parent) {
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(0,0,0,0);
        layout->setSpacing(3);
        name=new QLineEdit(this);
        name->setObjectName("openGateMarkerName");
        notes=new QTextEdit(this);
        notes->setObjectName("openGateMarkerNotes");
        notes->setAcceptRichText(false);
        notes->setPlaceholderText("Notes");
        notes->setMinimumHeight(0);
        notes->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        name->setPlaceholderText("Name");
        layout->addWidget(name);
        layout->addWidget(notes,1);
        name->installEventFilter(this);
        notes->installEventFilter(this);
        setStyleSheet("QLineEdit,QTextEdit { background:#191a1d; color:#f5f5f6; border:1px solid #4e5057; }");
        setToolTip("Return to save the name. Command + Return to save notes. Escape to cancel.");
        hide();
    }
    std::function<void(const MarkerText &,const MarkerText &)> commit;
    std::function<void()> done;
    void start(const MarkerText &value,bool focusNotes) {
        original=value;
        name->setText(value.name);
        notes->setPlainText(value.notes);
        show();
        if(focusNotes)notes->setFocus();
        else {name->setFocus();name->selectAll();}
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()!=QEvent::ShortcutOverride && event->type()!=QEvent::KeyPress)return false;
        auto *key=static_cast<QKeyEvent *>(event);
        const bool cancel=key->key()==Qt::Key_Escape;
        const bool confirm=(key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter) &&
            (object==name || (key->modifiers()&Qt::ControlModifier));
        if(!cancel && !confirm)return false;
        key->accept();
        if(event->type()==QEvent::KeyPress) {
            const MarkerText next{original.time,name->text(),notes->toPlainText()};
            hide();
            done();
            if(confirm && !(next==original))commit(original,next);
        }
        return true;
    }
private:
    MarkerText original;
    QLineEdit *name=nullptr;
    QTextEdit *notes=nullptr;
};
}
