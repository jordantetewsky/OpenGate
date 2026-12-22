// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletapprofiles.h"
#include "keyboardheldeditprofiles.h"
#include "keyboardlayereditingstate.h"
#include <memory>
#include "keyboarddelaycontrol.h"
#include <QDialogButtonBox>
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
    KeyboardGestureLayerWidget(QWidget *editor,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,Profile profile,QWidget *parent,std::shared_ptr<KeyboardLayerEditingState> state={})
        :QWidget(parent),editor(editor),state(state?std::move(state):std::make_shared<KeyboardLayerEditingState>(doubles,holds)),draft(this->state->draft),profile(std::move(profile)),transfer(this->state->transfer) {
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
        interval=new KeyboardDelayControl("keyboardDoubleTapInterval",this);
        interval->setToolTip(tr("Shorter intervals deliver the single-tap command sooner and require a faster second tap."));
        form->addRow(tr("This key’s delay"),interval);
        useDefault=new QPushButton(tr("Use Profile Default"),this);useDefault->setObjectName("keyboardUseDefaultDelay");form->addRow(useDefault);
        interval->changed=[this](int milliseconds){setKeyDelay(milliseconds);};
        connect(useDefault,&QPushButton::clicked,this,[this]{setKeyDelay(draft.entry(this->profile()).interval);});
        operation=new QComboBox(this);operation->setObjectName("keyboardLayerHeldOperation");operation->addItems({tr("Select an operation"),tr("Roll"),tr("Trim In"),tr("Trim Out"),tr("Audio Level"),tr("Move"),tr("Slip Source"),tr("Slip Destination"),tr("Transition Duration"),tr("Slide")});
        form->addRow(tr("Held operation"),operation);
        chord=new QKeySequenceEdit(this);chord->setObjectName("keyboardLayerChordKey");form->addRow(tr("Secondary key"),chord);
        assignment=new QLabel(this);assignment->hide();
        assignmentsTable=new QTreeWidget(this);assignmentsTable->setHeaderLabels({tr("Panel"),tr("Commands")});
        assignmentsTable->setRootIsDecorated(false);assignmentsTable->setAlternatingRowColors(true);
        assignmentsTable->header()->setSectionResizeMode(0,QHeaderView::Stretch);assignmentsTable->header()->setSectionResizeMode(1,QHeaderView::Stretch);
        assignmentsTable->setStyleSheet("QTreeWidget, QTreeWidget::item { background: #26272c; alternate-background-color: #222328; } QTreeWidget::item:alternate { background: #222328; } QTreeWidget::item:selected { background: #191a1d; }");
        layout->addWidget(assignmentsTable,1);
        status=new QLabel(this);status->setWordWrap(true);layout->addWidget(status);
        auto *footer=new QHBoxLayout;revertButton=new QPushButton(tr("Revert"),this);saveButton=new QPushButton(tr("Save"),this);
        saveButton->setObjectName("keyboardLayerSave");footer->addStretch();footer->addWidget(revertButton);footer->addWidget(saveButton);layout->addLayout(footer);
        connect(saveButton,&QPushButton::clicked,this,[this]{save();});
        connect(revertButton,&QPushButton::clicked,this,[this]{draft.revert(this->profile());report({});});
        connect(key,&QKeySequenceEdit::keySequenceChanged,this,[this]{refresh();});
        connect(chord,&QKeySequenceEdit::keySequenceChanged,this,[this]{refresh();if(browser && browser->isVisible())choose();});
        connect(behavior,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();if(browser && browser->isVisible())choose();});
        connect(operation,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int index){
            if(index>0 && !key->keySequence().isEmpty()) {
                auto &value=draft.entry(this->profile());
                if(!value.doubles.value(keyText()).toObject().isEmpty()){report(tr("Remove this key's Double Tap assignment before assigning a hold."));return;}
                auto hold=value.holds.value(keyText()).toObject();hold["operation"]=index;
                if(!hold.contains("chords"))hold["chords"]=QJsonObject{};value.holds[keyText()]=hold;report({});
            }
        });
        connect(assignmentsTable,&QTreeWidget::itemClicked,this,[this](QTreeWidgetItem *,int){choose(true);});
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
        if(browser==value)return;browser=value;if(!browser)return;
        browser->setRemoveAssignment([guard=QPointer<KeyboardGestureLayerWidget>(this)](const QString &id,const QString &label){if(guard)guard->removeAssignment(id,label);});
        browser->assignRequested=[this]{assignInline();};browser->catalogChanged=[this]{refresh();};
    }
    void copyDoubleTap() {if(!profile().isEmpty())transfer.copy(profile(),doubleTapLayer());}
    bool canPasteDoubleTap() const{return transfer.canPaste(profile());}
    void pasteDoubleTap() {if(canPasteDoubleTap())applyDoubleTap(transfer.clipboard());}
    void exportDoubleTap() {
        if(profile().isEmpty())return;
        const auto path=QFileDialog::getSaveFileName(this,tr("Export Double Tap Keys"),{},tr("Double Tap keys (*.json)"));
        if(!path.isEmpty())report(KeyboardDoubleTapTransfer::exportFile(path,doubleTapLayer()));
    }
    void importDoubleTap() {
        if(profile().isEmpty())return;
        const auto path=QFileDialog::getOpenFileName(this,tr("Import Double Tap Keys"),{},tr("Double Tap keys (*.json)"));
        if(path.isEmpty())return;
        KeyboardDoubleTapTransfer::Layer value;const auto error=KeyboardDoubleTapTransfer::importFile(path,value);
        if(error.isEmpty())applyDoubleTap(value);else report(error);
    }
    void editProfileDefault() {
        const auto preset=profile();if(preset.isEmpty())return;
        QDialog dialog(this);dialog.setWindowTitle(tr("Default Double Tap Delay"));auto *layout=new QVBoxLayout(&dialog);
        auto *label=new QLabel(tr("New Double Tap assignments in %1 use this delay. Existing assigned keys keep their own values.").arg(preset),&dialog);
        label->setWordWrap(true);layout->addWidget(label);
        auto *control=new KeyboardDelayControl("keyboardProfileDefaultInterval",&dialog);control->setValue(draft.entry(preset).interval);layout->addWidget(control);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(dialog.exec()==QDialog::Accepted && profile()==preset){draft.entry(preset).interval=control->value();report({});}
    }
    void resetDoubleTap() {
        if(profile().isEmpty())return;
        if(QMessageBox::question(this,tr("Reset Double Tap"),tr("Remove all Double Tap assignments in this keyboard profile?"))!=QMessageBox::Yes)return;
        auto &value=draft.entry(profile());value.doubles={};value.keyIntervals={};report({});
    }
    void removeAssignment(const QString &id,const QString &label) {
        if(profile().isEmpty())return;
        const auto value=draft.entry(profile());
        if(!isHold()) {
            for(auto it=value.doubles.begin();it!=value.doubles.end();++it)if(it.value().toObject()["command"]==id && displayKey(it.key())==label) {
                auto &entry=draft.entry(profile());entry.doubles.remove(it.key());entry.keyIntervals.remove(it.key());report({});return;
            }
            return;
        }
        for(auto it=value.holds.begin();it!=value.holds.end();++it) {
            auto hold=it.value().toObject();auto chords=hold["chords"].toObject();
            if(heldOperationId(hold["operation"].toInt())==id && displayKey(it.key())==label) {
                draft.entry(profile()).holds.remove(it.key());report({});return;
            }
            for(auto chord=chords.begin();chord!=chords.end();++chord)if(chord.value().toObject()["command"]==id && chordLabel(it.key(),chord.key())==label) {
                chords.remove(chord.key());hold["chords"]=chords;draft.entry(profile()).holds[it.key()]=hold;report({});return;
            }
        }
    }
    void selectKey(const QKeySequence &sequence){
        if(sequence.count()>1)return;
        key->setKeySequence(sequence);refresh();
        if(browser && browser->isVisible() && browser->assignmentAvailable()){
            if(sequence.isEmpty()){browser->cancelChoosing();browser->clearCommandSelection();}
            else choose(true);
        }
    }
    void refresh() {
        const auto active=profile();auto &value=draft.entry(active);profileLabel->setText(isHold()?tr("Hold + Jog Active Key"):tr("Double Tap Active Key"));profileLabel->setToolTip(active.isEmpty()?tr("Select a saved keyboard preset."):active);keyBadge->setText(key->keySequence().toString(QKeySequence::PortableText).replace("Ctrl+","Cmd  ").replace("Meta+","Ctrl  ").replace("Alt+","Opt  ").replace("Shift+","Shift  "));
        const bool hold=isHold(),valid=!active.isEmpty() && !key->keySequence().isEmpty() && key->keySequence().count()==1;
        operation->setVisible(hold);chord->setVisible(hold);
        const bool assigned=valid && value.doubles.contains(keyText());
        interval->setVisible(!hold);interval->setEnabled(assigned);useDefault->setVisible(!hold);useDefault->setEnabled(assigned);
        if(auto *label=form->labelForField(interval))label->setVisible(!hold);
        interval->setValue(value.keyIntervals.value(keyText()).toInt(value.interval));useDefault->setToolTip(tr("Copy this profile’s current default (%1 ms) to the selected key.").arg(value.interval));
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
        if(!valid && active.isEmpty())status->setText(tr("Select a saved keyboard preset."));
        else if(status->text()==tr("Select a saved keyboard preset."))status->clear();
        if(browser) {
            QHash<QString,QStringList> labels;
            if(hold)for(auto it=value.holds.begin();it!=value.holds.end();++it) {
                const auto binding=it.value().toObject();const auto id=heldOperationId(binding["operation"].toInt());
                if(!id.isEmpty())labels[id].append(displayKey(it.key()));
                const auto chords=binding["chords"].toObject();
                for(auto chord=chords.begin();chord!=chords.end();++chord)labels[chord.value().toObject()["command"].toString()].append(chordLabel(it.key(),chord.key()));
            } else for(auto it=value.doubles.begin();it!=value.doubles.end();++it)labels[it.value().toObject()["command"].toString()].append(displayKey(it.key()));
            browser->setAssignments(std::move(labels));
        }
        saveButton->setEnabled(dirty());revertButton->setEnabled(dirty());
    }
private:
    QPointer<QWidget> editor;
    std::shared_ptr<KeyboardLayerEditingState> state;
    KeyboardLayerDraft &draft;Profile profile;
    KeyboardDoubleTapTransfer &transfer;
    KeyboardDoubleTapTransfer::Layer doubleTapLayer() {
        const auto &entry=draft.entry(profile());return {entry.doubles,entry.keyIntervals,entry.interval};
    }
    void applyDoubleTap(const KeyboardDoubleTapTransfer::Layer &value) {
        const auto preset=profile();if(preset.isEmpty())return;
        auto &entry=draft.entry(preset);
        for(const auto &key:value.assignments.keys())if(entry.holds.contains(key)) {
            report(tr("Remove the held operation on %1 before importing this Double Tap layer.").arg(displayKey(key)));return;
        }
        if(!entry.doubles.isEmpty() && QMessageBox::question(this,tr("Replace Double Tap keys"),tr("Replace the Double Tap assignments in %1?").arg(preset))!=QMessageBox::Yes)return;
        if(profile()!=preset)return;
        auto &target=draft.entry(preset);target.doubles=value.assignments;target.keyIntervals=value.keyIntervals;target.interval=value.interval;report({});
    }
    QPointer<NativeCommandBrowser> browser;
    QString choosingPreset,choosingKey,choosingChord;bool choosingHold=false;
    QLabel *profileLabel,*assignment,*status,*keyBadge;
    QTreeWidget *assignmentsTable;
    QFormLayout *form;
    QComboBox *behavior,*operation;
    QKeySequenceEdit *key,*chord;
    KeyboardDelayControl *interval;
    QPushButton *saveButton,*revertButton,*useDefault;
    static QString displayKey(const QString &key){return QKeySequence::fromString(key,QKeySequence::PortableText).toString(QKeySequence::NativeText);}
    static QString chordLabel(const QString &first,const QString &second){return displayKey(first)+QString::fromUtf8(" → ")+displayKey(second);}
    static QString heldOperationId(int operation){const QStringList ids{QString(),"speed-editor.native.roll","speed-editor.native.trim-in","speed-editor.native.trim-out","speed-editor.native.audio-level","speed-editor.native.move","speed-editor.native.slip-source","speed-editor.native.slip-destination","speed-editor.native.transition-duration","speed-editor.native.slide"};return ids.value(operation); }
    bool isHold() const{return behavior->currentIndex()==1;}
    QString keyText() const{return key->keySequence().toString(QKeySequence::PortableText);}
    void setKeyDelay(int milliseconds) {
        if(profile().isEmpty() || isHold())return;
        auto &value=draft.entry(profile());const auto selected=keyText();
        if(!value.doubles.contains(selected) || value.keyIntervals.value(selected).toInt(value.interval)==milliseconds)return;
        value.keyIntervals[selected]=milliseconds;interval->setValue(milliseconds);
        status->setText(tr("Unsaved profile changes"));saveButton->setEnabled(dirty());revertButton->setEnabled(dirty());
        if(artworkChanged)artworkChanged();
    }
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
        const QStringList operations{"speed-editor.native.roll","speed-editor.native.trim-in","speed-editor.native.trim-out","speed-editor.native.audio-level","speed-editor.native.move","speed-editor.native.slip-source","speed-editor.native.slip-destination","speed-editor.native.transition-duration","speed-editor.native.slide"};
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
        } else {
            const auto selected=keyText();if(!value.doubles.contains(selected))value.keyIntervals[selected]=value.interval;
            value.doubles[selected]=QJsonObject{{"command",id},{"label",label}};
        }
        report({});
    }
    void choose(bool reveal=false) {
        if(!editor || profile().isEmpty() || key->keySequence().isEmpty())return;
        if(!isHold() && !draft.entry(profile()).holds.value(keyText()).toObject().isEmpty()){report(tr("Remove the held operation before assigning Double Tap to this key."));return;}
        if(browser && browser->isVisible() && browser->assignmentAvailable()) {
            choosingPreset=profile();choosingKey=keyText();choosingHold=isHold();choosingChord=chord->keySequence().toString(QKeySequence::PortableText);
            if(reveal){
                const auto &entry=draft.entry(choosingPreset);QString id;
                if(choosingHold){const auto hold=entry.holds.value(choosingKey).toObject();id=choosingChord.isEmpty()?heldOperationId(hold["operation"].toInt()):hold["chords"].toObject()[choosingChord].toObject()["command"].toString();}
                else id=entry.doubles.value(choosingKey).toObject()["command"].toString();
                if(!id.isEmpty())browser->revealCommand(id);else browser->clearCommandSelection();
            }
            browser->chooseFor(keyBadge->text(),false);return;
        }
        report(tr("Resolve command catalog unavailable."));
    }
};
}
