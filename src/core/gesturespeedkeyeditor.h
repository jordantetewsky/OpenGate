// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include <QHBoxLayout>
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
    void refresh() {
        name=preset();
        setEnabled(!name.isEmpty());
        const QSignalBlocker block(key);
        key->setKeySequence(name.isEmpty()?QKeySequence{}:draft.entry(name).speedKey);
    }
private:
    KeyboardLayerDraft &draft;
    std::function<QString()> preset;
    QString name;
    QKeySequenceEdit *key;
};
}
