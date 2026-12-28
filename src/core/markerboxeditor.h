// SPDX-License-Identifier: MIT
#pragma once
#include "markertext.h"
#include <QApplication>
#include <QTimer>
#include <optional>
#include <utility>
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
        setToolTip("Click away or press Command + Return to save. Escape cancels.");
        connect(name,&QLineEdit::textChanged,this,[this]{publish();});
        connect(notes,&QTextEdit::textChanged,this,[this]{publish();});
        connect(qApp,&QApplication::focusChanged,this,[this](QWidget *old,QWidget *next) {
            if(!editing || !old || !isAncestorOf(old) || (next && isAncestorOf(next)))return;
            QTimer::singleShot(0,this,[this]{
                auto *focus=QApplication::focusWidget();
                if(editing && (!focus || !isAncestorOf(focus)))finish(true);
            });
        });
        hide();
    }
    std::function<void(const MarkerText &,const MarkerText &)> commit;
    std::function<void(const MarkerText &)> changed;
    std::function<void()> done;
    std::optional<std::pair<MarkerText,MarkerText>> draft() const {
        if(!editing)return {};
        return std::make_pair(original,MarkerText{original.time,name->text(),notes->toPlainText()});
    }
    void finish(bool save) {
        const auto edit=draft();
        if(!edit)return;
        editing=false;
        hide();
        if(!save && changed)changed(original);
        done();
        if(save && !(edit->first==edit->second))commit(edit->first,edit->second);
    }
    void start(const MarkerText &value,bool focusNotes) {
        editing=false;
        original=value;
        name->setText(value.name);
        notes->setPlainText(value.notes);
        editing=true;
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
        if(event->type()==QEvent::KeyPress)finish(confirm);
        return true;
    }
private:
    bool editing=false;
    void publish() {
        if(editing && changed)changed({original.time,name->text(),notes->toPlainText()});
    }
    MarkerText original;
    QLineEdit *name=nullptr;
    QTextEdit *notes=nullptr;
};
}
