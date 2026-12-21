// SPDX-License-Identifier: MIT
#include "keyboard-layer-fixture.h"
#include "../../../src/core/keyboardlayerattachment.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir dir;assert(dir.isValid());
    Unbound::KeyboardDoubleTapProfiles doubles(dir.filePath("DoubleTap.json"));
    Unbound::KeyboardHeldEditProfiles holds(dir.filePath("HeldEdit.json"));
    const QKeySequence selected(Qt::Key_R),chord(Qt::Key_E);
    assert(doubles.assign("Editing",selected,"native.edit","Edit").isEmpty());
    assert(doubles.assign("Mixing",selected,"native.mix","Mix").isEmpty());
    QDialog editor;editor.resize(1100,720);
    auto *keyboard=new UiKeyboardLayout(&editor);keyboard->setGeometry(0,0,1050,240);
    auto *cmd=new QPushButton("Cmd",keyboard);cmd->setGeometry(20,165,100,20);
    auto *selector=new QPushButton("Editing",&editor);selector->setObjectName("buttonListPresets");selector->setGeometry(500,0,130,25);
    auto *info=new QWidget(&editor);info->setObjectName("frameKeyboardKeyInfo");info->setGeometry(0,250,480,430);
    int changes=0;
    Unbound::KeyboardLayerAttachment::install(&editor,doubles,holds,[]{return QString("Editing");},[&]{++changes;});
    auto *button=keyboard->findChild<QPushButton *>("openGateKeyboardDoubleTapSelector");
    assert(button && button->geometry().top()>cmd->geometry().bottom());
    button->click();
    auto *layer=dynamic_cast<Unbound::KeyboardGestureLayerWidget *>(info->findChild<QWidget *>("openGateKeyboardGestureLayer"));assert(layer);
    keyboard->selectKey(Qt::Key_R,0);
    auto *key=layer->findChild<QKeySequenceEdit *>("keyboardLayerSelectedKey");assert(key && key->keySequence()==selected);
    auto *clear=layer->findChild<QPushButton *>("keyboardLayerClearCommand");assert(clear && clear->isEnabled());
    clear->click();assert(doubles.assignments("Editing").isEmpty() && doubles.assignments("Mixing").size()==1);
    auto *behavior=layer->findChild<QComboBox *>("keyboardLayerBehavior");behavior->setCurrentIndex(1);
    auto *operation=layer->findChild<QComboBox *>("keyboardLayerHeldOperation");operation->setCurrentIndex(1);
    assert(holds.binding("Editing",selected).operation==Unbound::KeyboardHeldEditSession::Operation::Roll);
    assert(holds.assignChord("Editing",selected,chord,"extend-edit","Extend Edit to Playhead").isEmpty());
    auto *secondary=layer->findChild<QKeySequenceEdit *>("keyboardLayerChordKey");secondary->setKeySequence(chord);layer->refresh();
    assert(clear->isEnabled());clear->click();assert(holds.binding("Editing",selected).chords.empty());
    selector->setText("Mixing");layer->refresh();assert(operation->currentIndex()==0);behavior->setCurrentIndex(0);assert(clear->isEnabled());
    assert(changes>=3);button->click();assert(layer->isHidden());
    std::puts("Keyboard Double Tap selector, native key selection, per-preset clear and held-edit UI fixtures passed");
}
