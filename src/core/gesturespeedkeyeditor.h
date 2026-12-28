// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include <QHBoxLayout>
#include <QGridLayout>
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
        const auto searches=host->findChildren<QLineEdit *>();
        for(auto *candidate:searches)
            if(!isAncestorOf(candidate) && !results->isAncestorOf(candidate) &&
               !navigation->isAncestorOf(candidate)) {
                if(search){search=nullptr;break;}
                search=candidate;
            }
        category=navigation;
        if(!insert(host,results)) {
            deleteLater();
            return;
        }
        connect(navigation->selectionModel(),&QItemSelectionModel::currentChanged,this,[this]{filter();});
        if(search)connect(search,&QLineEdit::textChanged,this,[this]{filter();});
        filter();
    }
    void refresh() {
        name=preset();
        setEnabled(!name.isEmpty());
        const QSignalBlocker block(key);
        key->setKeySequence(name.isEmpty()?QKeySequence{}:draft.entry(name).speedKey);
    }
private:
    QPointer<QLineEdit> search;
    QPointer<QTreeView> category;
    void filter() {
        const auto query=search?search->text().trimmed():QString{};
        const bool selected=category && category->currentIndex().data().toString()=="OpenGate UI";
        const bool match=query.isEmpty()?selected:
            tr("Cycle Gesture Speed").contains(query,Qt::CaseInsensitive) ||
            tr("Toggle Gesture Speed").contains(query,Qt::CaseInsensitive);
        if(match)refresh();
        setVisible(match);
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
            if(box->direction()!=QBoxLayout::TopToBottom)return false;
            box->addWidget(this);
            return true;
        }
        return false;
    }
    KeyboardLayerDraft &draft;
    std::function<QString()> preset;
    QString name;
    QKeySequenceEdit *key;
};
}
