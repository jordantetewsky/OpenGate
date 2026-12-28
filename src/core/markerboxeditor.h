// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxfields.h"
#include "markerboxvalue.h"
#include <QApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPointer>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QTimer>
#include <QtMath>
#include <functional>
#include <optional>
#include <utility>

namespace Unbound {
// A single form is shared by hover, pinned and floating boxes. Only the
// read-only state changes during an edit. Resolve owns the document commit.
class MarkerBoxEditor final : public QWidget {
public:
    explicit MarkerBoxEditor(QWidget *parent):QWidget(parent) {
        auto *grid=new QGridLayout(this);
        grid->setContentsMargins(0,0,0,0);
        grid->setHorizontalSpacing(5);
        grid->setVerticalSpacing(3);
        grid->setColumnStretch(1,1);
        grid->setRowStretch(2,1);
        time=field("openGateMarkerTime",Qt::ElideMiddle);
        duration=field("openGateMarkerDuration",Qt::ElideMiddle);
        name=field("openGateMarkerName",Qt::ElideRight);
        notes=new QTextEdit(this);
        notes->setObjectName("openGateMarkerNotes");
        notes->setReadOnly(true);
        notes->setAcceptRichText(false);
        notes->setPlaceholderText("Add notes here…");
        notes->setMinimumSize(0,0);
        notes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        notes->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        name->setPlaceholderText("Name");
        timeLabel=label("Time");
        durationLabel=label("Duration");
        nameLabel=label("Name");
        notesLabel=label("Notes");
        auto *times=new QHBoxLayout;
        times->setContentsMargins(0,0,0,0);
        times->addWidget(timeLabel);
        times->addWidget(time,1);
        times->addWidget(durationLabel);
        times->addWidget(duration,1);
        grid->addLayout(times,0,0,1,2);
        grid->addWidget(nameLabel,1,0);
        grid->addWidget(name,1,1);
        grid->addWidget(notesLabel,2,0,Qt::AlignTop);
        grid->addWidget(notes,2,1);
        extra=new QLabel(this);
        extra->setTextFormat(Qt::PlainText);
        extra->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        grid->addWidget(extra,3,1);
        setStyleSheet("QLabel { color:#dbdce1; background:transparent; }"
                      "QLineEdit,QTextEdit { background:#191a1d; color:#f5f5f6; border:1px solid #101114; padding:2px; }"
                      "QLineEdit:focus,QTextEdit:focus { border-color:#e95950; }");
        for(auto *widget:targets()) {
            widget->setCursor(Qt::OpenHandCursor);
            widget->installEventFilter(parent);
        }
        name->installEventFilter(this);
        notes->installEventFilter(this);
        connect(name,&QLineEdit::textChanged,this,[this]{publish();});
        connect(notes,&QTextEdit::textChanged,this,[this]{publish();});
        connect(qApp,&QApplication::focusChanged,this,[this](QWidget *old,QWidget *next) {
            if(!editing || !old || !isAncestorOf(old) || (next && isAncestorOf(next)))return;
            QTimer::singleShot(0,this,[this]{
                auto *focus=QApplication::focusWidget();
                if(companion && companion->isVisible() &&
                   (!focus || focus==companion || companion->isAncestorOf(focus)))return;
                if(editing && (!focus || !isAncestorOf(focus)))finish(true);
            });
        });
    }
    void setScale(qreal factor) {
        auto *grid=static_cast<QGridLayout *>(layout());
        grid->setHorizontalSpacing(qRound(5*factor));
        grid->setVerticalSpacing(qRound(3*factor));
        for(auto *input:{time,duration,name})input->setFixedHeight(qRound(22*factor));
    }
    std::function<void(const MarkerText &,const MarkerText &)> commit;
    std::function<void(const MarkerText &)> changed;
    std::function<void(bool)> finished;
    QPointer<QWidget> companion;
    std::optional<std::pair<MarkerText,MarkerText>> draft() const {
        if(!editing)return {};
        return std::make_pair(original,MarkerText{original.time,name->text(),notes->toPlainText()});
    }
    bool draggable(QObject *object) const {
        if(editing && (object==name || object==notes->viewport()))return false;
        return object==time || object==duration || object==name || object==notes->viewport();
    }
    void readOnlyPreview() {
        for(auto *widget:targets())widget->unsetCursor();
    }
    void display(const MarkerBoxContent &content,const MarkerBoxFields &fields) {
        const auto visible=[&](QWidget *field,QLabel *caption,const QString &key){
            field->setVisible(fields.includes(key));
            caption->setVisible(fields.includes(key));
        };
        visible(time,timeLabel,"Start TC");
        visible(duration,durationLabel,"Duration");
        visible(name,nameLabel,"Name");
        visible(notes,notesLabel,"Notes");
        time->display(content.text.time);
        duration->display(content.columns.value("Duration"));
        if(!editing)name->display(content.text.name);
        if(notes->toPlainText()!=content.text.notes)notes->setPlainText(content.text.notes);
        const auto other=content.additional(fields);
        extra->setText(other);
        extra->setToolTip(other);
        extra->setVisible(!other.isEmpty());
    }
    int noteHeight() {
        if(notes->isHidden())return 0;
        // The hidden viewport retains its construction size until show().
        // Measure against the allocated field and its border and padding.
        const int inset=2*notes->frameWidth();
        notes->document()->setTextWidth(qMax(1,notes->width()-inset));
        return qCeil(notes->document()->size().height())+inset;
    }
    int noteFieldHeight() const {return notes->isHidden()?0:notes->height();}
    bool start(QObject *object,QPoint point,const MarkerText &value) {
        if(object!=name && object!=notes->viewport())return false;
        original=value;
        editing=true;
        editable(true);
        if(object==name) {
            name->setFocus();
            name->setCursorPosition(name->cursorPositionAt(point));
        } else {
            notes->setFocus();
            notes->setTextCursor(notes->cursorForPosition(point));
        }
        return true;
    }
    void finish(bool save) {
        const auto edit=draft();
        if(!edit)return;
        editing=false;
        editable(false);
        if(!save)changed(original);
        if(save && !(edit->first==edit->second))commit(edit->first,edit->second);
        if(finished)finished(save && !(edit->first==edit->second));
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(!editing || (event->type()!=QEvent::ShortcutOverride && event->type()!=QEvent::KeyPress))return false;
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
    MarkerBoxValue *field(const QString &id,Qt::TextElideMode mode) {
        auto *result=new MarkerBoxValue(this,mode);
        result->setObjectName(id);
        result->setReadOnly(true);
        result->setMinimumWidth(0);
        result->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        result->setFixedHeight(22);
        result->setFocusPolicy(Qt::NoFocus);
        return result;
    }
    QLabel *label(const QString &text) {
        auto *result=new QLabel(text,this);
        result->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        return result;
    }
    QList<QWidget *> targets() const {return {time,duration,name,notes->viewport()};}
    void editable(bool active) {
        name->editable(active);
        notes->setReadOnly(!active);
        name->setFocusPolicy(active?Qt::StrongFocus:Qt::NoFocus);
        notes->setFocusPolicy(active?Qt::StrongFocus:Qt::NoFocus);
        name->setCursor(active?Qt::IBeamCursor:Qt::OpenHandCursor);
        notes->viewport()->setCursor(active?Qt::IBeamCursor:Qt::OpenHandCursor);
        if(!active) {
            name->clearFocus();
            notes->clearFocus();
        }
    }
    void publish() {
        if(editing && changed)changed({original.time,name->text(),notes->toPlainText()});
    }
    bool editing=false;
    MarkerText original;
    MarkerBoxValue *time=nullptr,*duration=nullptr,*name=nullptr;
    QTextEdit *notes=nullptr;
    QLabel *timeLabel=nullptr,*durationLabel=nullptr,*nameLabel=nullptr,*notesLabel=nullptr,*extra=nullptr;
};
}
