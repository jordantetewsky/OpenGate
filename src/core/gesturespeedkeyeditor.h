// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include <QKeySequenceEdit>
#include <QLineEdit>
#include <QPointer>
#include <QSignalBlocker>
#include <QTreeView>

namespace Unbound {
// The native results tree owns the field. Its contextual binding lives in
// the same preset draft as the other keyboard layers.
class GestureSpeedKeyEditor : public QObject {
public:
    GestureSpeedKeyEditor(QObject *parent,KeyboardLayerDraft &draft,std::function<QString()> preset,
                          std::function<void()> changed)
        :QObject(parent),draft(draft),preset(std::move(preset)),changed(std::move(changed)) {}
    void present(QTreeView *results,const QModelIndex &row) {
        if(!row.isValid())return;
        const auto cell=row.sibling(row.row(),1);
        if(!cell.isValid())return;
        if(!key || results->indexWidget(cell)!=key) {
            key=new QKeySequenceEdit(results->viewport());
            key->setObjectName("openGateGestureSpeedKey");
            key->setToolTip(tr("Tap during a jog or drag to cycle Fine, Normal and Fast. The key keeps its usual action between gestures."));
            if(auto *field=key->findChild<QLineEdit *>())field->setClearButtonEnabled(true);
            results->setIndexWidget(cell,key);
            connect(key,&QKeySequenceEdit::keySequenceChanged,this,[this](const QKeySequence &sequence){
                if(name.isEmpty() || name!=preset())return;
                const auto single=sequence.isEmpty()?QKeySequence{}:QKeySequence(sequence[0]);
                auto &entry=draft.entry(name);
                if(GestureSpeedShortcut::valid(single))entry.speedKey=single;
                const QSignalBlocker block(key);
                key->setKeySequence(entry.speedKey);
                changed();
            });
        }
        const auto current=preset();
        if(current==name && key->isEnabled()==!name.isEmpty() && key->hasFocus())return;
        name=current;
        key->setEnabled(!name.isEmpty());
        const QSignalBlocker block(key);
        key->setKeySequence(name.isEmpty()?QKeySequence{}:draft.entry(name).speedKey);
    }
private:
    KeyboardLayerDraft &draft;
    std::function<QString()> preset;
    std::function<void()> changed;
    QString name;
    QPointer<QKeySequenceEdit> key;
};
}
