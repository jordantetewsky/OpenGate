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
    QImage diagram(1200,248,QImage::Format_RGB32);diagram.fill(QColor(40,40,46));
    QPainter painter(&diagram);painter.setPen(QPen(QColor(8,8,8),2));painter.setBrush(QColor(58,60,66));
    const int counts[]={21,21,21,17,17,12};
    for(int row=0;row<6;++row)for(int column=0;column<counts[row];++column) {
        painter.drawRoundedRect(QRect(147+column*42,8+row*40,36,row==0?18:32),3,3);
    }
    painter.end();
    const auto measured=Unbound::KeyboardLayerArtwork::detect(diagram);
    assert(measured.contains(Qt::Key_R) && measured.contains(Qt::Key_F19));
    assert(measured.value(Qt::Key_R).x()>300);
    diagram.fill(Qt::black);assert(Unbound::KeyboardLayerArtwork::detect(diagram).isEmpty());
    diagram.setPixelColor(450,50,QColor(240,40,35));
    const auto converted=Unbound::KeyboardLayerArtwork::blueSelectionStroke(diagram);
    assert(converted.pixelColor(450,50).blue()>converted.pixelColor(450,50).red());
    assert(converted.pixelColor(451,50).alpha()==0);
    QDialog editor;editor.resize(1100,720);
    auto *keyboard=new UiKeyboardLayout(&editor);keyboard->setGeometry(0,0,1050,240);
    auto *cmd=new QPushButton("Cmd",keyboard);cmd->setGeometry(20,165,100,20);
    auto *selector=new QPushButton("Editing",&editor);selector->setObjectName("buttonListPresets");selector->setGeometry(500,0,130,25);
    auto *options=new QToolButton(&editor);options->setObjectName("btnKeyboardMappingOptions");auto *presetMenu=new QMenu(options);options->setMenu(presetMenu);
    auto *info=new QWidget(&editor);info->setObjectName("frameKeyboardKeyInfo");info->setGeometry(0,250,480,430);
    int changes=0;
    Unbound::KeyboardLayerAttachment::install(&editor,doubles,holds,[]{return QString("Editing");},[&]{++changes;});
    auto *button=keyboard->findChild<QPushButton *>("openGateKeyboardDoubleTapSelector");
    assert(button && button->geometry().top()>cmd->geometry().bottom());
    keyboard->selectKey(Qt::Key_R,Qt::ShiftModifier|Qt::ControlModifier);
    button->click();
    auto *layer=dynamic_cast<Unbound::KeyboardGestureLayerWidget *>(info->findChild<QWidget *>("openGateKeyboardGestureLayer"));assert(layer);
    auto *key=layer->findChild<QKeySequenceEdit *>("keyboardLayerSelectedKey");
    assert(key && key->keySequence()==QKeySequence(Qt::Key_R|Qt::ShiftModifier|Qt::ControlModifier));
    keyboard->selectKey(Qt::Key_R,0);assert(key->keySequence()==selected);
    auto *save=layer->findChild<QPushButton *>("keyboardLayerSave");assert(save);
    auto *delay=layer->findChild<QSpinBox *>("keyboardDoubleTapInterval");
    auto *slider=layer->findChild<QSlider *>("keyboardDoubleTapIntervalSlider");
    assert(delay && slider && delay->value()==120 && slider->value()==120);
    slider->setValue(140);assert(delay->value()==140 && save->isEnabled());
    delay->setValue(155);assert(slider->value()==155);save->click();
    assert(doubles.keyIntervalMs("Editing","R")==155 && doubles.keyIntervalMs("Mixing","R")==120);
    auto *useDefault=layer->findChild<QPushButton *>("keyboardUseDefaultDelay");assert(useDefault);useDefault->click();save->click();
    assert(doubles.keyIntervalMs("Editing","R")==120);
    auto *defaultAction=presetMenu->findChild<QAction *>("openGateDefaultDoubleTapDelay");assert(defaultAction);
    QTimer::singleShot(0,&editor,[&]{
        auto *dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget());assert(dialog);
        auto *defaultSlider=dialog->findChild<QSlider *>("keyboardProfileDefaultIntervalSlider");
        auto *defaultSpin=dialog->findChild<QSpinBox *>("keyboardProfileDefaultInterval");
        assert(defaultSlider && defaultSpin && defaultSpin->value()==120);
        defaultSlider->setValue(170);assert(defaultSpin->value()==170);dialog->accept();
    });
    defaultAction->trigger();assert(save->isEnabled() && doubles.intervalMs("Editing")==120);save->click();
    assert(doubles.intervalMs("Editing")==170 && doubles.keyIntervalMs("Editing","R")==120 && doubles.intervalMs("Mixing")==120);
    layer->removeAssignment("native.edit",selected.toString(QKeySequence::NativeText));assert(doubles.assignments("Editing").size()==1 && save->isEnabled());
    save->click();assert(doubles.assignments("Editing").isEmpty() && doubles.assignments("Mixing").size()==1);
    auto *behavior=layer->findChild<QComboBox *>("keyboardLayerBehavior");behavior->setCurrentIndex(1);
    auto *operation=layer->findChild<QComboBox *>("keyboardLayerHeldOperation");operation->setCurrentIndex(1);
    assert(holds.binding("Editing",selected).operation==Unbound::KeyboardHeldEditSession::Operation::None);
    save->click();assert(holds.binding("Editing",selected).operation==Unbound::KeyboardHeldEditSession::Operation::Roll);
    assert(holds.assignChord("Editing",selected,chord,"extend-edit","Extend Edit to Playhead").isEmpty());
    auto *secondary=layer->findChild<QKeySequenceEdit *>("keyboardLayerChordKey");secondary->setKeySequence(chord);layer->refresh();
    layer->removeAssignment("extend-edit",selected.toString(QKeySequence::NativeText)+QString::fromUtf8(" → ")+chord.toString(QKeySequence::NativeText));assert(!holds.binding("Editing",selected).chords.empty());save->click();assert(holds.binding("Editing",selected).chords.empty());
    selector->setText("Mixing");layer->refresh();assert(operation->currentIndex()==0);behavior->setCurrentIndex(0);assert(layer->doubleTapAssignments().size()==1);
    auto *copy=presetMenu->findChild<QAction *>("openGateCopyDoubleTapKeys");auto *paste=presetMenu->findChild<QAction *>("openGatePasteDoubleTapKeys");assert(copy && paste && !paste->isEnabled());
    copy->trigger();assert(!layer->canPasteDoubleTap());selector->setText("Editing");layer->refresh();
    assert(layer->canPasteDoubleTap());QMetaObject::invokeMethod(presetMenu,"aboutToShow",Qt::DirectConnection);assert(paste->isEnabled());
    // The source key conflicts with Editing's held operation; retain both profiles.
    paste->trigger();assert(layer->doubleTapAssignments().isEmpty());
    selector->setText("Transfer target");layer->refresh();paste->trigger();assert(layer->doubleTapAssignments().size()==1 && doubles.assignments("Transfer target").isEmpty());
    save->click();assert(doubles.assignments("Transfer target")==doubles.assignments("Mixing"));
    Unbound::KeyboardDoubleTapTransfer::Layer payload{doubles.assignments("Mixing"),doubles.keyIntervals("Mixing"),doubles.intervalMs("Mixing")},restored;
    const auto path=dir.filePath("transfer.json");assert(Unbound::KeyboardDoubleTapTransfer::exportFile(path,payload).isEmpty());
    assert(Unbound::KeyboardDoubleTapTransfer::importFile(path,restored).isEmpty() && restored.assignments==payload.assignments && restored.keyIntervals==payload.keyIntervals && restored.interval==payload.interval);
    assert(changes>=3);button->click();assert(layer->isHidden());
    std::puts("Keyboard Double Tap selector, native key selection, per-preset clear and held-edit UI fixtures passed");
}
