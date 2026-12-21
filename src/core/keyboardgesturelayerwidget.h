// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletapprofiles.h"
#include "keyboardheldeditprofiles.h"
#include "nativecommandbrowser.h"
#include "nativecommanddispatch.h"
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

namespace Unbound {
// Edits opt-in keyboard layers for the selected native preset. The native
// key diagram selects a key; this panel never changes its original binding.
class KeyboardGestureLayerWidget : public QWidget {
public:
    using Profile=std::function<QString()>;
    KeyboardGestureLayerWidget(QWidget *editor,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,Profile profile,QWidget *parent)
        :QWidget(parent),editor(editor),doubles(doubles),holds(holds),profile(std::move(profile)) {
        setAutoFillBackground(true);setObjectName("openGateKeyboardGestureLayer");
        auto *layout=new QVBoxLayout(this);
        profileLabel=new QLabel(this);layout->addWidget(profileLabel);
        behavior=new QComboBox(this);behavior->setObjectName("keyboardLayerBehavior");behavior->addItems({tr("Double Tap"),tr("Hold + Jog")});layout->addWidget(behavior);
        form=new QFormLayout;layout->addLayout(form);
        key=new QKeySequenceEdit(this);key->setObjectName("keyboardLayerSelectedKey");form->addRow(tr("Selected key"),key);
        interval=new QSpinBox(this);interval->setObjectName("keyboardDoubleTapInterval");
        interval->setRange(KeyboardDoubleTapProfiles::minIntervalMs,KeyboardDoubleTapProfiles::maxIntervalMs);
        interval->setSingleStep(10);interval->setSuffix(tr(" ms"));
        interval->setToolTip(tr("Shorter intervals deliver the single-tap command sooner and require a faster second tap."));
        form->addRow(tr("Single-tap delay"),interval);
        connect(interval,&QSpinBox::editingFinished,this,[this]{
            const auto active=this->profile();
            if(interval->value()!=this->doubles.intervalMs(active))report(this->doubles.setIntervalMs(active,interval->value()));
        });
        operation=new QComboBox(this);operation->setObjectName("keyboardLayerHeldOperation");operation->addItems({tr("Select an operation"),tr("Roll"),tr("Trim In"),tr("Trim Out")});
        form->addRow(tr("Held operation"),operation);
        chord=new QKeySequenceEdit(this);chord->setObjectName("keyboardLayerChordKey");form->addRow(tr("Secondary key"),chord);
        assignment=new QLabel(this);assignment->setWordWrap(true);form->addRow(tr("Command"),assignment);
        assign=new QPushButton(tr("Choose command…"),this);clear=new QPushButton(tr("Remove command"),this);clear->setObjectName("keyboardLayerClearCommand");
        auto *actions=new QHBoxLayout;actions->addWidget(assign);actions->addWidget(clear);layout->addLayout(actions);
        removeHold=new QPushButton(tr("Remove held operation"),this);removeHold->setObjectName("keyboardLayerRemoveHold");layout->addWidget(removeHold);
        reset=new QPushButton(tr("Reset Double Tap layer"),this);layout->addWidget(reset);
        status=new QLabel(this);status->setWordWrap(true);layout->addWidget(status);layout->addStretch();
        connect(key,&QKeySequenceEdit::keySequenceChanged,this,[this]{refresh();});
        connect(chord,&QKeySequenceEdit::keySequenceChanged,this,[this]{refresh();});
        connect(behavior,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});
        connect(operation,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int index){
            if(index>0 && !key->keySequence().isEmpty()) {
                const auto active=this->profile();
                if(!this->doubles.assignments(active)[keyText()].toObject().isEmpty()){report(tr("Remove this key's Double Tap assignment before assigning a hold."));return;}
                report(this->holds.assignHold(active,key->keySequence(),KeyboardHeldEditSession::Operation(index)));
            }
        });
        connect(assign,&QPushButton::clicked,this,[this]{choose();});
        connect(clear,&QPushButton::clicked,this,[this]{report(isHold()?this->holds.removeChord(this->profile(),key->keySequence(),chord->keySequence()):this->doubles.remove(this->profile(),key->keySequence()));});
        connect(removeHold,&QPushButton::clicked,this,[this]{report(this->holds.removeHold(this->profile(),key->keySequence()));});
        connect(reset,&QPushButton::clicked,this,[this]{if(QMessageBox::question(this,tr("Reset Double Tap"),tr("Remove all Double Tap assignments in this keyboard profile?"))==QMessageBox::Yes)report(this->doubles.clear(this->profile()));});
        refresh();
    }
    std::function<void()> changed;
    void selectKey(const QKeySequence &sequence){if(sequence.count()==1){key->setKeySequence(sequence);refresh();}}
    void refresh() {
        const auto active=profile();profileLabel->setText(tr("Keyboard profile: %1").arg(active));
        const bool hold=isHold(),valid=!active.isEmpty() && !key->keySequence().isEmpty() && key->keySequence().count()==1;
        operation->setVisible(hold);chord->setVisible(hold);
        interval->setVisible(!hold);interval->setEnabled(!active.isEmpty());
        if(auto *label=form->labelForField(interval))label->setVisible(!hold);
        const QSignalBlocker intervalBlocker(interval);interval->setValue(doubles.intervalMs(active));
        if(auto *label=form->labelForField(operation))label->setVisible(hold);
        if(auto *label=form->labelForField(chord))label->setVisible(hold);
        auto binding=holds.assignments(active)[keyText()].toObject();
        const QSignalBlocker blocker(operation);operation->setCurrentIndex(binding["operation"].toInt());operation->setEnabled(hold && valid);
        chord->setEnabled(hold && valid && !binding.isEmpty());
        const auto selected=hold?binding["chords"].toObject()[chord->keySequence().toString(QKeySequence::PortableText)].toObject():this->doubles.assignments(active)[keyText()].toObject();
        assignment->setText(selected.isEmpty()?tr("Unassigned"):selected["label"].toString());
        assign->setEnabled(valid && (!hold || (!binding.isEmpty() && !chord->keySequence().isEmpty())));
        clear->setEnabled(!selected.isEmpty());removeHold->setVisible(hold);removeHold->setEnabled(valid && !binding.isEmpty());reset->setVisible(!hold);
    }
private:
    QPointer<QWidget> editor;
    KeyboardDoubleTapProfiles &doubles;KeyboardHeldEditProfiles &holds;Profile profile;
    QLabel *profileLabel,*assignment,*status;
    QFormLayout *form;
    QComboBox *behavior,*operation;
    QKeySequenceEdit *key,*chord;
    QSpinBox *interval;
    QPushButton *assign,*clear,*removeHold,*reset;
    bool isHold() const{return behavior->currentIndex()==1;}
    QString keyText() const{return key->keySequence().toString(QKeySequence::PortableText);}
    void report(const QString &error){status->setText(error.isEmpty()?tr("Saved to this keyboard profile."):error);refresh();if(error.isEmpty() && changed)changed();}
    void choose() {
        if(!editor)return;
        if(!isHold() && !holds.assignments(profile())[keyText()].toObject().isEmpty()){report(tr("Remove the held operation before assigning Double Tap to this key."));return;}
        QDialog dialog(this);dialog.setWindowTitle(tr("Choose Resolve command"));dialog.resize(780,520);
        auto *layout=new QVBoxLayout(&dialog);auto *browser=new NativeCommandBrowser(&dialog);layout->addWidget(browser);
        auto *notice=new QLabel(tr("Choose a verified native Application command."),&dialog);layout->addWidget(notice);
        if(!browser->bind(editor)){report(tr("Resolve command catalog unavailable."));return;}
        QString id,label;
        browser->assignRequested=[&]{const auto selected=browser->selectedCommand();
            if(!NativeCommandDispatch::supports(browser->commandDescriptor(selected))){notice->setText(tr("Native delivery for this command is unavailable."));browser->chooseFor(keyText());return;}
            id=selected;label=browser->commandLabel(id);dialog.accept();};
        browser->chooseFor(keyText());if(dialog.exec()!=QDialog::Accepted || id.isEmpty())return;
        report(isHold()?holds.assignChord(profile(),key->keySequence(),chord->keySequence(),id,label):doubles.assign(profile(),key->keySequence(),id,label));
    }
};
}
