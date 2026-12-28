// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QTreeView>
#include <QLineEdit>
#include <QPointer>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>

namespace Unbound {
class GestureSpeedKeyEditor : public QWidget {
public:
    GestureSpeedKeyEditor(QWidget *parent,KeyboardLayerDraft &draft,std::function<QString()> preset,
                          std::function<void()> changed):QWidget(parent),draft(draft),preset(std::move(preset)) {
        setObjectName("openGateGestureSpeedKeyEditor");
        auto *row=new QHBoxLayout(this);
        row->setContentsMargins(4,2,4,2);
        row->addWidget(new QLabel(tr("Cycle Gesture Speed"),this));
        row->addStretch();
        key=new QKeySequenceEdit(this);
        key->setObjectName("openGateGestureSpeedKey");
        key->setMaximumWidth(140);
        key->setToolTip(tr("Tap during a jog or drag to cycle Fine, Normal and Fast. The key keeps its usual action between gestures."));
        row->addWidget(key);
        auto *clear=new QPushButton(tr("Clear"),this);
        clear->setAutoDefault(false);
        row->addWidget(clear);
        connect(clear,&QPushButton::clicked,key,&QKeySequenceEdit::clear);
        connect(key,&QKeySequenceEdit::keySequenceChanged,this,[this,changed](const QKeySequence &sequence){
            if(name.isEmpty() || name!=this->preset())return;
            const auto single=sequence.isEmpty()?QKeySequence{}:QKeySequence(sequence[0]);
            if(!GestureSpeedShortcut::valid(single) || sequence!=single) {
                const QSignalBlocker block(key);
                key->setKeySequence(GestureSpeedShortcut::valid(single)?single:this->draft.entry(name).speedKey);
            }
            this->draft.entry(name).speedKey=key->keySequence();
            changed();
        });
    }
    // Keep the contextual binding in the native results pane. Resolve owns
    // the search and its action records. A separate field avoids assigning
    // the same key to two global Resolve actions.
    void attach(QWidget *host,QTreeView *results,QTreeView *navigation) {
        category=navigation;
        for(auto *candidate:host->findChildren<QLineEdit *>()) {
            if(isAncestorOf(candidate) || (results && results->isAncestorOf(candidate)) ||
               (navigation && navigation->isAncestorOf(candidate)))continue;
            searches.append(candidate);
            connect(candidate,&QLineEdit::textChanged,this,[this]{filter();});
        }
        if(!insert(host,results)) {
            deleteLater();
            return;
        }
        if(navigation && navigation->selectionModel())
            connect(navigation->selectionModel(),&QItemSelectionModel::currentChanged,this,[this]{filter();});
        filter();
    }
    void refresh() {
        name=preset();
        setEnabled(!name.isEmpty());
        const QSignalBlocker block(key);
        key->setKeySequence(name.isEmpty()?QKeySequence{}:draft.entry(name).speedKey);
    }
private:
    QList<QPointer<QLineEdit>> searches;
    QPointer<QHeaderView> header;
    int headerHeight=0;
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==header && event->type()==QEvent::Resize && !isHidden())
            setGeometry(0,headerHeight,header->width(),sizeHint().height());
        return QWidget::eventFilter(object,event);
    }
    QPointer<QTreeView> category;
    void filter() {
        QString query;
        for(const auto &candidate:searches) {
            if(!candidate || candidate->isHidden())continue;
            const auto text=candidate->text().trimmed();
            if(text.isEmpty())continue;
            query=text;
            if(candidate->hasFocus() || candidate->isVisible())break;
        }
        const bool selected=category && category->currentIndex().data().toString()=="OpenGate UI";
        const bool match=query.isEmpty()?selected:
            tr("Cycle Gesture Speed").contains(query,Qt::CaseInsensitive) ||
            tr("Toggle Gesture Speed").contains(query,Qt::CaseInsensitive);
        if(match)refresh();
        if(header && match==isHidden()) {
            if(match)headerHeight=header->height();
            header->setFixedHeight(headerHeight+(match?sizeHint().height():0));
            if(match)setGeometry(0,headerHeight,header->width(),sizeHint().height());
        }
        setVisible(match);
        if(match)raise();
    }
    bool insert(QWidget *host,QTreeView *results) {
        for(auto *item=static_cast<QWidget *>(results);item && item!=host;item=item->parentWidget()) {
            auto *parent=item->parentWidget();
            auto *layout=parent?parent->layout():nullptr;
            if(!layout || layout->indexOf(item)<0)continue;
            if(auto *box=qobject_cast<QBoxLayout *>(layout)) {
                if(box->direction()!=QBoxLayout::TopToBottom)continue;
                box->insertWidget(box->indexOf(item),this);
                return true;
            }
            if(auto *grid=qobject_cast<QGridLayout *>(layout)) {
                int row,column,height,width;
                grid->getItemPosition(grid->indexOf(item),&row,&column,&height,&width);
                grid->addWidget(this,grid->rowCount(),column,1,width);
                return true;
            }
        }
        if(auto *box=qobject_cast<QBoxLayout *>(host->layout())) {
            if(box->direction()==QBoxLayout::TopToBottom) {
                box->addWidget(this);
                return true;
            }
        }
        // Some native editors position their trees directly. Reserve space
        // below the column headings without covering a native shortcut row.
        if(!results || !results->header() || results->header()->isHidden())return false;
        header=results->header();
        headerHeight=header->height();
        setParent(header);
        hide();
        header->installEventFilter(this);
        return true;
    }
    KeyboardLayerDraft &draft;
    std::function<QString()> preset;
    QString name;
    QKeySequenceEdit *key;
};
}
