// SPDX-License-Identifier: MIT
#pragma once
#include <QDialog>
#include <QLabel>
#include <QPushButton>

namespace Unbound {
// Reads the native editor's displayed preset and its native Save state.
// A clean editor can be rebuilt from Resolve's active preset without losing
// single-key edits. Sidecar drafts are owned independently by the layer model.
class NativeKeyboardPresetEditor {
public:
    static QString displayed(QDialog *editor) {
        auto *label=editor?editor->findChild<QLabel *>("lblPresetName"):nullptr;
        if(!label)return {};
        auto name=label->text().trimmed();if(name.endsWith('*'))name.chop(1);return name.trimmed();
    }
    static bool pending(QDialog *editor) {
        if(!editor)return false;
        if(auto *label=editor->findChild<QLabel *>("lblPresetName"))if(label->text().trimmed().endsWith('*'))return true;
        for(auto *button:editor->findChildren<QPushButton *>())if(button->text().trimmed()=="Save" &&
            button->objectName()!="openGateKeyboardFooterSave" && button->objectName()!="keyboardLayerSave" && button->isEnabled())return true;
        return false;
    }
};
}
