// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardchordprofiles.h"
#include "keyboardheldeditprofiles.h"
#include "keyboarddelaycontrol.h"
#include "nativecommandbrowser.h"
#include "nativecommanddispatch.h"
#include "nativeshortcutcontext.h"
#include <QFileDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QScrollBar>
#include <QTreeWidget>
#include <QHeaderView>

namespace Unbound {
// Projects one chord and the active preset's assignment inventory into the
// existing native command browser; the shared draft owns persistence.
class KeyboardChordWidget : public QWidget {
  public:
    KeyboardChordWidget(KeyboardChordDraft &draft, std::function<QString()> profile, QWidget *parent)
        : QWidget(parent), draft(draft), profile(std::move(profile)) {
        setObjectName("openGateKeyboardChords");
        setAutoFillBackground(true);
        setFocusPolicy(Qt::StrongFocus);
        setStyleSheet("QWidget#openGateKeyboardChords { background: #39352b; border: 1px solid #76602e; }");
        auto *layout = new QVBoxLayout(this);
        auto *header = new QHBoxLayout;
        layout->addLayout(header);
        auto *title = new QLabel(tr("Active Chord"), this);
        title->setStyleSheet("color: #e8bd61; font-weight: 600;");
        header->addWidget(title);
        badge = new QLabel(this);
        badge->setWordWrap(true);
        badge->setStyleSheet("color: #e8bd61;");
        header->addWidget(badge, 1);
        auto *reset = new QPushButton(tr("Reset"), this);
        reset->setToolTip(tr("Clear the selected keys without removing a saved chord."));
        header->addWidget(reset);
        connect(reset, &QPushButton::clicked, this, [this] {
            selected.keys.clear();
            refresh(true);
        });
        behavior = new QComboBox(this);
        behavior->addItems({tr("Press"), tr("Hold"), tr("Hold + Jog")});
        layout->addWidget(behavior);
        auto *form = new QFormLayout;
        layout->addLayout(form);
        delay = new KeyboardDelayControl("keyboardChordWindow", this, KeyboardChordProfiles::minWindow,
                                         KeyboardChordProfiles::maxWindow, KeyboardChordProfiles::defaultWindow);
        hold = new KeyboardDelayControl("keyboardChordHold", this, KeyboardChordProfiles::minHold,
                                        KeyboardChordProfiles::maxHold, KeyboardChordProfiles::defaultHold);
        form->addRow(tr("Recognition"), delay);
        delay->setToolTip(tr("Maximum time between the first and last key pressed. Releasing an unmatched key resolves it early."));
        form->addRow(tr("Hold delay"), hold);
        holdLabel = form->labelForField(hold);
        auto *useDefault = new QPushButton(tr("Use Profile Default"), this);
        layout->addWidget(useDefault);
        connect(useDefault, &QPushButton::clicked, this, [this] {
            const auto value = this->draft.entry(this->profile());
            setTiming(value.window, value.hold);
        });
        delay->changed = [this](int value) { setTiming(value, hold->value()); };
        hold->changed = [this](int value) { setTiming(delay->value(), value); };
        auto *split = new QSplitter(Qt::Vertical, this);
        split->setObjectName("openGateChordAssignmentDivider");
        split->setProperty("openGatePersistSplitter", true);
        split->setChildrenCollapsible(false);
        layout->addWidget(split, 1);
        panels = table(split, {tr("Panel"), tr("Commands")});
        panels->setObjectName("openGateChordContexts");
        auto *lower = new QWidget(split);
        auto *bottom = new QVBoxLayout(lower);
        bottom->setContentsMargins(0, 4, 0, 0);
        bottom->addWidget(new QLabel(tr("Assigned Chords"), lower));
        inventory = table(lower, {tr("Chord"), tr("Command"), tr("Panel")});
        inventory->setObjectName("openGateAssignedChords");
        bottom->addWidget(inventory, 1);
        split->setStretchFactor(0, 1);
        split->setStretchFactor(1, 1);
        status = new QLabel(this);
        status->setWordWrap(true);
        layout->addWidget(status);
        connect(panels, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int) {
            context = item->data(0, Qt::UserRole).toString();
            refresh(true);
        });
        connect(inventory, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int) {
            selected = KeyboardChord::decode(item->data(0, Qt::UserRole).toString());
            context = item->data(1, Qt::UserRole).toString();
            refresh(true);
        });
        connect(behavior, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
            auto row = record();
            auto entries = row["assignments"].toObject();
            auto binding = entries[context].toObject();
            if (!binding.isEmpty()) {
                const bool jog = isJog(binding["command"].toString());
                if (jog != (behavior->currentIndex() == 2)) {
                    status->setText(tr("Choose a compatible command for this behavior."));
                    return;
                }
                binding["behavior"] = behaviorName();
                entries[context] = binding;
                row["assignments"] = entries;
                write(row);
            } else
                updateHold();
        });
    }
    std::function<void()> changed;
    KeyboardChord selection() const {
        return selected;
    }
    bool selectedAssigned() {
        return draft.entry(profile()).bindings.contains(selected.id());
    }
    bool awaitingCapture() const {
        return !pendingCommand.isEmpty();
    }
    void cancelCapture() {
        pendingCommand.clear();
        selected.keys.clear();
        refresh(false);
    }
    void completeCapture() {
        if (!pendingCommand.isEmpty() && selected.keys.size() >= 2) {
            const auto id = pendingCommand;
            pendingCommand.clear();
            assign(id);
        }
    }
    QJsonObject bindings() {
        return draft.entry(profile()).bindings;
    }
    bool available() const {
        return draft.available();
    }
    void setBrowser(NativeCommandBrowser *value) {
        browser = value;
        if (!browser)
            return;
        browser->assignRequested = [this] {
            pendingCommand.clear();
            assign(browser->selectedCommand());
        };
        browser->catalogChanged = [this] { refresh(false); };
        browser->setRemoveAssignment([this](const QString &id, const QString &label) { remove(id, label); });
        browser->choiceCanceled = [this] { pendingCommand.clear(); };
        browser->beginAssignment = [this](QString id) {
            pendingCommand = id;
            selected.keys.clear();
            refresh(false);
            status->setText(tr("Press a chord, or select its keys and press Return to assign."));
        };
        refresh(false);
    }
    void addKey(int combined, bool toggle = false) {
        if (!combined) {
            selected.keys.clear();
            refresh(true);
            return;
        }
        const int key = KeyboardChord::physical(combined);
        selected.modifiers = combined & KeyboardChord::modifierMask;
        if (!KeyboardChord::modifierKey(key) && key != Qt::Key_unknown) {
            if (toggle && selected.keys.contains(key))
                selected.keys.remove(key);
            else if (selected.keys.size() < 8)
                selected.keys.insert(key);
        }
        refresh(true);
    }
    void modifiers(int value) {
        selected.modifiers = value & KeyboardChord::modifierMask;
        refresh(true);
    }
    void selectNativeKey(int combined,int mods) {
        selected.keys.clear();selected.modifiers=mods & KeyboardChord::modifierMask;
        if(combined && !KeyboardChord::modifierKey(KeyboardChord::physical(combined))) {
            const int key=KeyboardChord::physical(combined);selected.keys.insert(key);
            const auto value=draft.entry(profile());
            QString match;int count=0;
            for(auto it=value.bindings.begin();it!=value.bindings.end();++it) {
                const auto chord=KeyboardChord::decode(it.key());
                if(chord.modifiers==selected.modifiers && chord.keys.contains(key) && !it.value().toObject()["assignments"].toObject().isEmpty()) {
                    match=it.key();++count;
                }
            }
            if(count==1) {
                selected=KeyboardChord::decode(match);
                const auto entries=value.bindings[match].toObject()["assignments"].toObject();
                if(!entries.contains(context))context=entries.keys().value(0);
            }
        }
        refresh(true);
        if(inventory->currentItem())inventory->scrollToItem(inventory->currentItem());
        else if(selected.keys.size()==1)for(int i=0;i<inventory->topLevelItemCount();++i) {
            auto item=inventory->topLevelItem(i);const auto chord=KeyboardChord::decode(item->data(0,Qt::UserRole).toString());
            if(chord.modifiers==selected.modifiers && chord.keys.contains(*selected.keys.begin())){inventory->scrollToItem(item);break;}
        }
    }
    void selectPhysical(const QSet<int> &keys, int mods) {
        selected.keys = keys;
        selected.modifiers = mods;
        refresh(true);
    }
    void refresh(bool reveal) {
        const int panelScroll = panels->verticalScrollBar()->value(),
                  inventoryScroll = inventory->verticalScrollBar()->value();
        const auto value = draft.entry(profile());
        const auto row = value.bindings.value(selected.id()).toObject();
        const auto entries = row["assignments"].toObject();
        badge->setText(selected.keys.isEmpty() ? tr("Select keys") : selected.label());
        const auto active = entries.value(context).toObject();
        {
            const QSignalBlocker block(behavior);
            if (!active.isEmpty())
                behavior->setCurrentIndex(active["behavior"] == "jog" ? 2 : active["behavior"] == "hold" ? 1 : 0);
        }
        delay->setValue(row["window"].toInt(value.window));
        hold->setValue(row["hold"].toInt(value.hold));
        updateHold();
        const bool valid = selected.keys.size() >= 2 && available() && !profile().isEmpty();
        delay->setEnabled(valid);
        hold->setEnabled(valid);
        behavior->setEnabled(valid);
        panels->clear();
        QList<NativeCommandIdentity::Context> scopes{{QString(), tr("Application")}};
        if (browser)
            for (const auto &item : browser->contexts())
                if (!item.id.isEmpty())
                    scopes.append(item);
        QHash<QString, QString> labels;
        for (const auto &scope : scopes) {
            labels[scope.id] = scope.label;
            auto *item = new QTreeWidgetItem(panels, {scope.label, entries[scope.id].toObject()["label"].toString()});
            item->setData(0, Qt::UserRole, scope.id);
            if (scope.id == context)
                panels->setCurrentItem(item);
        }
        inventory->clear();
        QHash<QString, QStringList> assignments;
        for (auto it = value.bindings.begin(); it != value.bindings.end(); ++it) {
            const auto keys = KeyboardChord::decode(it.key());
            const auto entries = it.value().toObject()["assignments"].toObject();
            for (auto a = entries.begin(); a != entries.end(); ++a) {
                const auto b = a.value().toObject();
                const auto label = keys.label();
                auto *item =
                    new QTreeWidgetItem(inventory, {label, b["label"].toString(), labels.value(a.key(), a.key())});
                item->setData(0, Qt::UserRole, it.key());
                item->setData(1, Qt::UserRole, a.key());
                if (it.key() == selected.id() && a.key() == context)
                    inventory->setCurrentItem(item);
                assignments[b["command"].toString()].append(assignmentLabel(label, a.key()));
            }
        }
        panels->verticalScrollBar()->setValue(panelScroll);
        inventory->verticalScrollBar()->setValue(inventoryScroll);
        if (browser && isVisible()) {
            browser->setAssignments(assignments);
            if(reveal && active.isEmpty())browser->clearCommandSelection();
            if (valid) {
                if (reveal && !active.isEmpty())
                    browser->revealCommand(active["command"].toString());
                browser->chooseFor(selected.label(), false);
            } else
                browser->cancelChoosing();
        }
        if (status->text() == tr("Unsaved chord assignments") && !draft.dirty(profile()))
            status->clear();
        if (changed)
            changed();
    }
    void defaultTiming() {
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Default Chord Timing"));
        auto *form = new QFormLayout(&dialog);
        auto value = draft.entry(profile());
        auto *recognition =
            new KeyboardDelayControl("keyboardChordDefaultWindow", &dialog, KeyboardChordProfiles::minWindow,
                                     KeyboardChordProfiles::maxWindow, value.window);
        auto *held = new KeyboardDelayControl("keyboardChordDefaultHold", &dialog, KeyboardChordProfiles::minHold,
                                              KeyboardChordProfiles::maxHold, value.hold);
        form->addRow(tr("Recognition"), recognition);
        form->addRow(tr("Hold delay"), held);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() == QDialog::Accepted) {
            auto &entry = draft.entry(profile());
            entry.window = recognition->value();
            entry.hold = held->value();
            refresh(false);
        }
    }
    void copy() {
        draft.copy(profile());
    }
    bool canPaste() const {
        return draft.canPaste(profile());
    }
    void paste() {
        if (canPaste())
            replace(draft.copied());
    }
    void exportLayer() {
        const auto path = QFileDialog::getSaveFileName(this, tr("Export Chords"), {}, tr("Chord profiles (*.json)"));
        if (!path.isEmpty())
            status->setText(KeyboardChordDraft::exportFile(path, draft.entry(profile())));
    }
    void importLayer() {
        const auto path = QFileDialog::getOpenFileName(this, tr("Import Chords"), {}, tr("Chord profiles (*.json)"));
        if (path.isEmpty())
            return;
        KeyboardChordProfiles::Layer value;
        const auto error = KeyboardChordDraft::importFile(path, value);
        if (error.isEmpty())
            replace(value);
        else
            status->setText(error);
    }

  private:
    KeyboardChordDraft &draft;
    std::function<QString()> profile;
    KeyboardChord selected;
    QString context;
    QPointer<NativeCommandBrowser> browser;
    QString pendingCommand;
    QLabel *badge, *status;
    QComboBox *behavior;
    KeyboardDelayControl *delay, *hold;
    QWidget *holdLabel;
    QTreeWidget *panels, *inventory;
    static QTreeWidget *table(QWidget *parent, const QStringList &labels) {
        auto *view = new QTreeWidget(parent);
        view->setHeaderLabels(labels);
        view->setRootIsDecorated(false);
        view->setAlternatingRowColors(true);
        view->header()->setSectionResizeMode(QHeaderView::Stretch);
        return view;
    }
    static bool isJog(const QString &id) {
        return KeyboardHeldEditProfiles::operationForCommand(id) > 0;
    }
    QString behaviorName() const {
        return QStringList{"press", "hold", "jog"}.value(behavior->currentIndex());
    }
    QString assignmentLabel(const QString &label, const QString &scope) const {
        return scope.isEmpty() ? label : label + " · " + scope;
    }
    void updateHold() {
        hold->setVisible(behavior->currentIndex() == 1);
        if (holdLabel)
            holdLabel->setVisible(behavior->currentIndex() == 1);
    }
    QJsonObject record() {
        return draft.entry(profile()).bindings[selected.id()].toObject();
    }
    void write(QJsonObject row) {
        if (selected.keys.size() < 2 || profile().isEmpty() || !available())
            return;
        auto &entry = draft.entry(profile());
        if (row["assignments"].toObject().isEmpty())
            entry.bindings.remove(selected.id());
        else
            entry.bindings[selected.id()] = row;
        refresh(false);
        status->setText(tr("Unsaved chord assignments"));
    }
    void setTiming(int window, int held) {
        auto row = record();
        if (row.isEmpty()) {
            delay->setValue(window);
            hold->setValue(held);
            return;
        }
        row["window"] = window;
        row["hold"] = held;
        draft.entry(profile()).bindings[selected.id()] = row;
        delay->setValue(window);
        hold->setValue(held);
        status->setText(tr("Unsaved chord assignments"));
        if (changed)
            changed();
    }
    void assign(const QString &id) {
        if (!browser || !isVisible() || selected.keys.size() < 2 || profile().isEmpty())
            return;
        if (!NativeCommandDispatch::supports(browser->commandDescriptor(id)) && !isJog(id)) {
            status->setText(tr("Native delivery for this command is unavailable."));
            refresh(false);
            return;
        }
        if (isJog(id) != (behavior->currentIndex() == 2)) {
            status->setText(tr("Choose Hold + Jog for native continuous operations, or Press/Hold for commands."));
            refresh(false);
            return;
        }
        if (!context.isEmpty() && !NativeShortcutContext::describe(context + ".chord").known) {
            status->setText(tr("This panel context is not yet available for chord dispatch."));
            refresh(false);
            return;
        }
        auto row = record();
        auto entries = row["assignments"].toObject();
        entries[context] =
            QJsonObject{{"command", id}, {"label", browser->commandLabel(id)}, {"behavior", behaviorName()}};
        row["assignments"] = entries;
        row["window"] = delay->value();
        row["hold"] = hold->value();
        write(row);
    }
    void remove(const QString &id, const QString &label) {
        auto &value = draft.entry(profile());
        for (auto it = value.bindings.begin(); it != value.bindings.end(); ++it) {
            auto row = it.value().toObject();
            auto entries = row["assignments"].toObject();
            for (auto a = entries.begin(); a != entries.end(); ++a)
                if (a.value().toObject()["command"] == id &&
                    assignmentLabel(KeyboardChord::decode(it.key()).label(), a.key()) == label) {
                    entries.remove(a.key());
                    const auto key = it.key();
                    if (entries.isEmpty())
                        value.bindings.remove(key);
                    else {
                        row["assignments"] = entries;
                        value.bindings[key] = row;
                    }
                    refresh(false);
                    return;
                }
        }
    }
    void replace(const KeyboardChordProfiles::Layer &value) {
        const auto preset = profile();
        if (preset.isEmpty() || !available())
            return;
        if (!draft.entry(preset).bindings.isEmpty() &&
            QMessageBox::question(this, tr("Replace Chords"), tr("Replace the chord assignments in %1?").arg(preset)) !=
                QMessageBox::Yes)
            return;
        if (profile() == preset) {
            draft.entry(preset) = value;
            refresh(false);
        }
    }
};
} // namespace Unbound
