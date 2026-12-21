// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletapprofiles.h"
#include "keyboardheldeditprofiles.h"
#include "keyboardlayerdraft.h"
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
#include <QTreeWidget>
#include <QHeaderView>

namespace Unbound {
// Edits opt-in keyboard layers for the selected native preset. The native
// key diagram selects a key; this panel never changes its original binding.
class KeyboardGestureLayerWidget : public QWidget {
public:
    using Profile=std::function<QString()>;
    KeyboardGestureLayerWidget(QWidget *editor,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,Profile profile,QWidget *parent)
        :QWidget(parent),editor(editor),draft(doubles,holds),profile(std::move(profile)) {
        setAutoFillBackground(true);setObjectName("openGateKeyboardGestureLayer");
        auto *layout=new QVBoxLayout(this);
        auto *heading=new QHBoxLayout;
        profileLabel=new QLabel(tr("Double Tap Active Key"),this);
        profileLabel->setStyleSheet("font-weight: 600; color: #87bcf4;");heading->addWidget(profileLabel);heading->addStretch();
        keyBadge=new QLabel(this);keyBadge->setStyleSheet("QLabel { border: 1px solid #579bdf; border-radius: 4px; padding: 6px; color: #b6d8ff; }");heading->addWidget(keyBadge);layout->addLayout(heading);
        setStyleSheet("QWidget#openGateKeyboardGestureLayer { background: #293747; border: 1px solid #365675; }");
        behavior=new QComboBox(this);behavior->setObjectName("keyboardLayerBehavior");behavior->addItems({tr("Double Tap"),tr("Hold + Jog")});layout->addWidget(behavior);
        form=new QFormLayout;layout->addLayout(form);
        key=new QKeySequenceEdit(this);key->setObjectName("keyboardLayerSelectedKey");key->hide();
        interval=new QSpinBox(this);interval->setObjectName("keyboardDoubleTapInterval");
        interval->setRange(KeyboardDoubleTapProfiles::minIntervalMs,KeyboardDoubleTapProfiles::maxIntervalMs);
        interval->setSingleStep(10);interval->setSuffix(tr(" ms"));
        interval->setToolTip(tr("Shorter intervals deliver the single-tap command sooner and require a faster second tap."));
        form->addRow(tr("Single-tap delay"),interval);
        connect(interval,QOverload<int>::of(&QSpinBox::valueChanged),this,[this]{
            auto &value=draft.entry(this->profile());
            if(interval->value()!=value.interval){value.interval=interval->value();report({});}
        });
        operation=new QComboBox(this);operation->setObjectName("keyboardLayerHeldOperation");operation->addItems({tr("Select an operation"),tr("Roll"),tr("Trim In"),tr("Trim Out"),tr("Audio Level")});
        form->addRow(tr("Held operation"),operation);
        chord=new QKeySequenceEdit(this);chord->setObjectName("keyboardLayerChordKey");form->addRow(tr("Secondary key"),chord);
        assignment=new QLabel(this);assignment->hide();
        assignmentsTable=new QTreeWidget(this);assignmentsTable->setHeaderLabels({tr("Panel"),tr("Commands")});
        assignmentsTable->setRootIsDecorated(false);assignmentsTable->setAlternatingRowColors(true);
        assignmentsTable->header()->setSectionResizeMode(0,QHeaderView::Stretch);assignmentsTable->header()->setSectionResizeMode(1,QHeaderView::Stretch);
        assignmentsTable->setStyleSheet("QTreeWidget, QTreeWidget::item { background: #26272c; alternate-background-color: #222328; } QTreeWidget::item:alternate { background: #222328; } QTreeWidget::item:selected { background: #191a1d; }");
        layout->addWidget(assignmentsTable,1);
        assign=new QPushButton(tr("Choose command…"),this);clear=new QPushButton(tr("Remove command"),this);clear->setObjectName("keyboardLayerClearCommand");
        auto *actions=new QHBoxLayout;actions->addWidget(assign);actions->addWidget(clear);layout->addLayout(actions);assign->hide();
        removeHold=new QPushButton(tr("Remove held operation"),this);removeHold->setObjectName("keyboardLayerRemoveHold");layout->addWidget(removeHold);
        reset=new QPushButton(tr("Reset Double Tap layer"),this);layout->addWidget(reset);
        status=new QLabel(this);status->setWordWrap(true);layout->addWidget(status);
        auto *footer=new QHBoxLayout;revertButton=new QPushButton(tr("Revert"),this);saveButton=new QPushButton(tr("Save"),this);
        saveButton->setObjectName("keyboardLayerSave");footer->addStretch();footer->addWidget(revertButton);footer->addWidget(saveButton);layout->addLayout(footer);
        connect(saveButton,&QPushButton::clicked,this,[this]{save();});
        connect(revertButton,&QPushButton::clicked,this,[this]{draft.revert(this->profile());report({});});
        connect(key,&QKeySequenceEdit::keySequenceChanged,this,[this]{refresh();});
        connect(chord,&QKeySequenceEdit::keySequenceChanged,this,[this]{refresh();});
        connect(behavior,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});
        connect(operation,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int index){
            if(index>0 && !key->keySequence().isEmpty()) {
                auto &value=draft.entry(this->profile());
                if(!value.doubles.value(keyText()).toObject().isEmpty()){report(tr("Remove this key's Double Tap assignment before assigning a hold."));return;}
                auto hold=value.holds.value(keyText()).toObject();hold["operation"]=index;
                if(!hold.contains("chords"))hold["chords"]=QJsonObject{};value.holds[keyText()]=hold;report({});
            }
        });
        connect(assign,&QPushButton::clicked,this,[this]{choose();});
        connect(assignmentsTable,&QTreeWidget::itemClicked,this,[this](QTreeWidgetItem *,int){choose();});
        connect(clear,&QPushButton::clicked,this,[this]{
            auto &value=draft.entry(this->profile());
            if(isHold()){auto hold=value.holds.value(keyText()).toObject(),chords=hold["chords"].toObject();
                chords.remove(chord->keySequence().toString(QKeySequence::PortableText));hold["chords"]=chords;value.holds[keyText()]=hold;}
            else value.doubles.remove(keyText());report({});
        });
        connect(removeHold,&QPushButton::clicked,this,[this]{draft.entry(this->profile()).holds.remove(keyText());report({});});
        connect(reset,&QPushButton::clicked,this,[this]{if(QMessageBox::question(this,tr("Reset Double Tap"),tr("Remove all Double Tap assignments in this keyboard profile?"))==QMessageBox::Yes){draft.entry(this->profile()).doubles={};report({});}});
        refresh();
    }
    std::function<void()> changed,artworkChanged;
    void useExternalSave(){saveButton->hide();revertButton->hide();}
    void revert(){draft.revert(profile());report({});}
    bool assignOperationFromCatalog(const QString &id){return assignNativeOperation(id);}
    QJsonObject doubleTapAssignments(){return draft.entry(profile()).doubles;}
    QString selectedProfile() const{return profile();}
    bool dirty() const{return draft.dirty(profile());}
    bool save() {
        const auto error=draft.save(profile());status->setText(error.isEmpty()?tr("Profile saved."):error);refresh();
        if(error.isEmpty() && changed)changed();return error.isEmpty();
    }
    void setInlineBrowser(NativeCommandBrowser *value) {
        browser=value;if(!browser)return;
        browser->assignRequested=[this]{assignInline();};browser->catalogChanged=[this]{refresh();};
    }
    void selectKey(const QKeySequence &sequence){if(sequence.count()==1){key->setKeySequence(sequence);refresh();if(browser && browser->isVisible() && browser->assignmentAvailable())choose();}}
    void refresh() {
        const auto active=profile();auto &value=draft.entry(active);profileLabel->setText(isHold()?tr("Hold + Jog Active Key"):tr("Double Tap Active Key"));profileLabel->setToolTip(active.isEmpty()?tr("Select a saved keyboard preset."):active);keyBadge->setText(key->keySequence().toString(QKeySequence::PortableText).replace("Ctrl+","Cmd  ").replace("Meta+","Ctrl  ").replace("Alt+","Opt  ").replace("Shift+","Shift  "));
        const bool hold=isHold(),valid=!active.isEmpty() && !key->keySequence().isEmpty() && key->keySequence().count()==1;
        operation->setVisible(hold);chord->setVisible(hold);
        interval->setVisible(!hold);interval->setEnabled(!active.isEmpty());
        if(auto *label=form->labelForField(interval))label->setVisible(!hold);
        const QSignalBlocker intervalBlocker(interval);interval->setValue(value.interval);
        if(auto *label=form->labelForField(operation))label->setVisible(hold);
        if(auto *label=form->labelForField(chord))label->setVisible(hold);
        auto binding=value.holds.value(keyText()).toObject();
        const QSignalBlocker blocker(operation);operation->setCurrentIndex(binding["operation"].toInt());operation->setEnabled(hold && valid);
        chord->setEnabled(hold && valid && !binding.isEmpty());
        const auto selected=hold?binding["chords"].toObject()[chord->keySequence().toString(QKeySequence::PortableText)].toObject():value.doubles.value(keyText()).toObject();
        assignment->setText(selected.isEmpty()?tr("Unassigned"):selected["label"].toString());
        QStringList panels{tr("Application")};
        if(browser)for(const auto &scope:browser->contexts())if(!scope.label.isEmpty() && !panels.contains(scope.label))panels.append(scope.label);
        QStringList existing;for(int i=0;i<assignmentsTable->topLevelItemCount();++i)existing.append(assignmentsTable->topLevelItem(i)->text(0));
        if(existing!=panels){assignmentsTable->clear();for(const auto &panel:panels)new QTreeWidgetItem(assignmentsTable,{panel,{}});}
        for(int i=0;i<assignmentsTable->topLevelItemCount();++i){auto *row=assignmentsTable->topLevelItem(i);row->setText(1,row->text(0)==tr("Application")?selected["label"].toString():QString());}
        assign->setEnabled(valid);if(!valid && active.isEmpty())status->setText(tr("Select a saved keyboard preset."));
        else if(status->text()==tr("Select a saved keyboard preset."))status->clear();
        clear->setEnabled(!selected.isEmpty());removeHold->setVisible(hold);removeHold->setEnabled(valid && !binding.isEmpty());reset->setVisible(!hold);saveButton->setEnabled(dirty());revertButton->setEnabled(dirty());
    }
private:
    QPointer<QWidget> editor;
    KeyboardLayerDraft draft;Profile profile;
    QPointer<NativeCommandBrowser> browser;
    QString choosingPreset,choosingKey,choosingChord;bool choosingHold=false;
    QLabel *profileLabel,*assignment,*status,*keyBadge;
    QTreeWidget *assignmentsTable;
    QFormLayout *form;
    QComboBox *behavior,*operation;
    QKeySequenceEdit *key,*chord;
    QSpinBox *interval;
    QPushButton *assign,*clear,*removeHold,*reset,*saveButton,*revertButton;
    bool isHold() const{return behavior->currentIndex()==1;}
    QString keyText() const{return key->keySequence().toString(QKeySequence::PortableText);}
    void report(const QString &error){status->setText(error.isEmpty()?(dirty()?tr("Unsaved profile changes"):tr("Profile unchanged")):error);refresh();if(artworkChanged)artworkChanged();}
    void assignInline() {
        if(!browser || choosingPreset!=profile() || choosingKey!=keyText() || choosingHold!=isHold() || (choosingHold && choosingChord!=chord->keySequence().toString(QKeySequence::PortableText)))return;
        const auto id=browser->selectedCommand();
        if(assignNativeOperation(id))return;
        if(!NativeCommandDispatch::supports(browser->commandDescriptor(id))) {report(tr("Native delivery for this command is unavailable."));choose();return;}
        assignValue(id,browser->commandLabel(id));
        choose();
    }
    bool assignNativeOperation(const QString &id) {
        const QStringList operations{"speed-editor.native.roll","speed-editor.native.trim-in","speed-editor.native.trim-out","speed-editor.native.audio-level"};
        const int selected=operations.indexOf(id);
        if(selected<0)return false;
        if(profile().isEmpty() || keyText().isEmpty())return false;
        if(!draft.entry(profile()).doubles.value(keyText()).toObject().isEmpty()) {report(tr("Remove this key's Double Tap assignment before assigning a held operation."));return true;}
        behavior->setCurrentIndex(1);operation->setCurrentIndex(selected+1);return true;
    }
    void assignValue(const QString &id,const QString &label) {
        auto &value=draft.entry(profile());
        if(isHold()) {
            const auto second=chord->keySequence().toString(QKeySequence::PortableText);
            if(second.isEmpty() || second==keyText()){report(tr("Choose a different secondary key."));return;}
            auto hold=value.holds.value(keyText()).toObject(),chords=hold["chords"].toObject();
            if(hold.isEmpty()){report(tr("Select a held operation first."));return;}
            chords[second]=QJsonObject{{"command",id},{"label",label}};hold["chords"]=chords;value.holds[keyText()]=hold;
        } else value.doubles[keyText()]=QJsonObject{{"command",id},{"label",label}};
        report({});
    }
    void choose() {
        if(!editor || profile().isEmpty() || key->keySequence().isEmpty())return;
        if(!isHold() && !draft.entry(profile()).holds.value(keyText()).toObject().isEmpty()){report(tr("Remove the held operation before assigning Double Tap to this key."));return;}
        if(browser && browser->isVisible() && browser->assignmentAvailable()) {
            choosingPreset=profile();choosingKey=keyText();choosingHold=isHold();choosingChord=chord->keySequence().toString(QKeySequence::PortableText);
            browser->chooseFor(keyText(),false);return;
        }
        QDialog dialog(this);dialog.setWindowTitle(tr("Choose Resolve command"));dialog.resize(780,520);
        auto *layout=new QVBoxLayout(&dialog);auto *browser=new NativeCommandBrowser(&dialog);layout->addWidget(browser);
        auto *notice=new QLabel(tr("Choose a verified native Application command."),&dialog);layout->addWidget(notice);
        if(!browser->bind(editor)){report(tr("Resolve command catalog unavailable."));return;}
        QString id,label;
        browser->assignRequested=[&]{const auto selected=browser->selectedCommand();
            if(assignNativeOperation(selected)){dialog.reject();return;}
            if(!NativeCommandDispatch::supports(browser->commandDescriptor(selected))){notice->setText(tr("Native delivery for this command is unavailable."));browser->chooseFor(keyText());return;}
            id=selected;label=browser->commandLabel(id);dialog.accept();};
        browser->chooseFor(keyText());if(dialog.exec()!=QDialog::Accepted || id.isEmpty())return;
        assignValue(id,label);
    }
};
}
