// SPDX-License-Identifier: MIT
#include "keyboard-layer-fixture.h"
#include "../../../src/core/keyboardlayerattachment.h"
#include "../../../src/platforms/macos/keyboardchordinput.h"
#include <QApplication>
#include <QEventLoop>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>
using namespace Unbound;
static void waitMs(int value) {
    QEventLoop loop;
    QTimer::singleShot(value, &loop, &QEventLoop::quit);
    loop.exec();
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir dir;
    assert(dir.isValid());
    KeyboardChord pair{{Qt::Key_I, Qt::Key_O}, 0}, triple{{Qt::Key_I, Qt::Key_O, Qt::Key_P}, 0};
    assert(KeyboardChord::decode(pair.id()).keys == pair.keys);
    assert((KeyboardChord{{Qt::Key_O, Qt::Key_I}, 0}).id() == pair.id());
    KeyboardChordProfiles profiles(dir.filePath("chords.json"));
    KeyboardChordDraft draft(&profiles);
    auto &layer = draft.entry("Edit");
    assert(layer.window == 100);
    layer.bindings[pair.id()] = QJsonObject{{"window", 55},
                                            {"hold", 300},
                                            {"assignments", QJsonObject{{"", QJsonObject{{"command", "markResetInOut"},
                                                                                         {"label", "Clear In and Out"},
                                                                                         {"behavior", "press"}}}}}};
    assert(draft.dirty("Edit") && profiles.layer("Edit").bindings.isEmpty());
    assert(draft.save("Edit").isEmpty());
    draft.copy("Edit");
    assert(!draft.canPaste("Edit") && draft.canPaste("Other"));
    draft.entry("Other") = draft.copied();
    assert(draft.save("Other").isEmpty());
    assert(KeyboardChordDraft::exportFile(dir.filePath("export.json"), draft.copied()).isEmpty());
    KeyboardChordProfiles::Layer imported;
    assert(KeyboardChordDraft::importFile(dir.filePath("export.json"), imported).isEmpty() &&
           imported == profiles.layer("Edit"));
    assert(KeyboardChordProfiles(dir.filePath("chords.json")).layer("Other") == imported);
    QWidget target;
    KeyboardChordInput input(nullptr);
    QList<KeyboardChordInput::Route> routes{{pair, "pair", "press", 40, 300}};
    QStringList fired;
    int replay = 0, ended = 0;
    input.routes = [&](int) { return routes; };
    input.valid = [] { return true; };
    input.execute = [&](const auto &route) { fired.append(route.command); };
    input.replay = [&](const auto &) { ++replay; };
    input.endJog = [&] { ++ended; };
    auto edge = [&](QEvent::Type type, int key, Qt::KeyboardModifiers mods = Qt::NoModifier, bool repeat = false) {
        QKeyEvent event(type, key, mods, QString(), repeat);
        return input.handle(&target, &event);
    };
    assert(!edge(QEvent::KeyPress, Qt::Key_A));
    assert(edge(QEvent::KeyPress, Qt::Key_O));
    assert(edge(QEvent::KeyPress, Qt::Key_I));
    assert(fired == QStringList{"pair"});
    assert(edge(QEvent::KeyPress, Qt::Key_I, Qt::NoModifier, true));
    assert(edge(QEvent::KeyRelease, Qt::Key_I));
    assert(edge(QEvent::KeyRelease, Qt::Key_O));
    assert(replay == 0);
    assert(edge(QEvent::KeyPress, Qt::Key_I));
    assert(!edge(QEvent::KeyRelease, Qt::Key_I));
    assert(replay == 1);
    routes.append({triple, "triple", "press", 80, 300});
    assert(edge(QEvent::KeyPress, Qt::Key_I));
    assert(edge(QEvent::KeyPress, Qt::Key_O));
    assert(fired.size() == 1);
    assert(edge(QEvent::KeyPress, Qt::Key_P));
    assert(fired.last() == "triple");
    for (int key : triple.keys)
        assert(edge(QEvent::KeyRelease, key));
    assert(edge(QEvent::KeyPress, Qt::Key_I));
    assert(edge(QEvent::KeyPress, Qt::Key_O));
    waitMs(110);
    assert(fired.last() == "pair");
    for (int key : pair.keys)
        assert(edge(QEvent::KeyRelease, key));
    auto shifted = pair;
    shifted.modifiers = Qt::SHIFT;
    routes = {{shifted, "shifted", "press", 40, 300}};
    assert(!edge(QEvent::KeyPress, Qt::Key_I));
    assert(edge(QEvent::KeyPress, Qt::Key_I, Qt::ShiftModifier));
    assert(edge(QEvent::KeyPress, Qt::Key_O, Qt::ShiftModifier));
    assert(fired.last() == "shifted");
    for (int key : pair.keys)
        assert(edge(QEvent::KeyRelease, key));
    routes = {{pair, "held", "hold", 40, 100}};
    assert(edge(QEvent::KeyPress, Qt::Key_I));
    assert(edge(QEvent::KeyPress, Qt::Key_O));
    waitMs(120);
    assert(fired.last() == "held");
    for (int key : pair.keys)
        assert(edge(QEvent::KeyRelease, key));
    routes = {{pair, "jog", "jog", 40, 300}};
    assert(edge(QEvent::KeyPress, Qt::Key_I));
    assert(edge(QEvent::KeyPress, Qt::Key_O));
    assert(fired.last() == "jog");
    assert(edge(QEvent::KeyRelease, Qt::Key_O));
    assert(ended == 1);
    assert(edge(QEvent::KeyRelease, Qt::Key_I));
    assert(ended == 1);
    // Assembled entry: native selector, chord capture, assignment, inventory,
    // shared native Save and the native preset identity.
    QDialog editor;
    editor.resize(1300, 920);
    auto *keyboard = new UiKeyboardLayout(&editor);
    keyboard->setGeometry(0, 0, 1250, 240);
    auto *preset = new QLabel("UI Editing", &editor);
    preset->setObjectName("lblPresetName");
    auto *options = new QToolButton(&editor);
    options->setObjectName("btnKeyboardMappingOptions");
    auto *menu = new QMenu(options);
    options->setMenu(menu);
    auto *info = new QWidget(&editor);
    info->setObjectName("frameKeyboardKeyInfo");
    info->setGeometry(0, 245, 440, 620);
    auto *host = new UiActionsEditorCommandsWidgetImp(&editor);
    host->setGeometry(450, 245, 820, 620);
    auto *view = new QTreeView(host);
    QStandardItemModel model;
    auto *group = new QStandardItem("Mark");
    model.appendRow({group, new QStandardItem});
    group->appendRow({new QStandardItem("Clear In and Out"), new QStandardItem});
    view->setModel(&model);
    auto *nativeSave = new QPushButton("Save", &editor);
    nativeSave->setGeometry(1150, 875, 100, 25);
    nativeSave->setEnabled(false);
    KeyboardDoubleTapProfiles doubles(dir.filePath("double.json"));
    KeyboardHeldEditProfiles holds(dir.filePath("holds.json"));
    auto state = std::make_shared<KeyboardLayerEditingState>(doubles, holds, &profiles);
    auto loader = [](QAbstractItemModel *source) {
        NativeCommandIdentity::Snapshot snapshot;
        auto index = source->index(0, 0, source->index(0, 0));
        snapshot.ids[index] = "markResetInOut";
        snapshot.commands["markResetInOut"] = {"markResetInOut", "markResetInOut", {}};
        return snapshot;
    };
    KeyboardLayerAttachment::install(
        &editor, doubles, holds, [] { return QString("UI Editing"); }, [] {}, loader, state);
    editor.show();
    app.processEvents();
    auto *button = editor.findChild<QPushButton *>("openGateKeyboardChordSelector");
    assert(button);
    button->click();
    app.processEvents();
    auto *widget = dynamic_cast<KeyboardChordWidget *>(editor.findChild<QWidget *>("openGateKeyboardChords"));
    assert(widget && widget->isVisible());
    keyboard->selectKey(Qt::Key_I, 0);
    keyboard->selectKey(Qt::Key_O, 0);
    app.processEvents();
    assert(widget->selection().keys == pair.keys);
    auto *browser = dynamic_cast<NativeCommandBrowser *>(editor.findChild<QWidget *>("openGateDeviceCommandBrowser"));
    assert(browser && browser->revealCommand("markResetInOut"));
    assert(browser->assignRequested);
    browser->assignRequested();
    auto *inventory = widget->findChild<QTreeWidget *>("openGateAssignedChords");
    assert(inventory && inventory->topLevelItemCount() == 1);
    auto *footer = editor.findChild<QPushButton *>("openGateKeyboardFooterSave");
    assert(footer && footer->isVisible());
    footer->click();
    assert(profiles.layer("UI Editing").bindings.contains(pair.id()));
    keyboard->selectKey(Qt::Key_P, 0);
    assert(widget->selection().keys == triple.keys);
    inventory->itemClicked(inventory->topLevelItem(0), 0);
    assert(widget->selection().keys == pair.keys && browser->selectedCommand() == "markResetInOut");
    QAction *copyChord = nullptr;
    for (auto *action : menu->actions())
        if (action->text() == "Copy Chord Assignments")
            copyChord = action;
    assert(copyChord);
    copyChord->trigger();
    auto *paste = menu->findChild<QAction *>("openGatePasteChords");
    assert(paste && !paste->isEnabled());
    preset->setText("Second Native Profile");
    QMetaObject::invokeMethod(menu, "aboutToShow");
    assert(paste->isEnabled());
    paste->trigger();
    assert(state->chordDraft.dirty("Second Native Profile"));
    footer->click();
    assert(profiles.layer("Second Native Profile").bindings.contains(pair.id()));
    QApplication::setActiveWindow(&editor);
    widget->setFocus(Qt::OtherFocusReason);
    app.processEvents();
    assert(QApplication::focusWidget() == widget);
    QKeyEvent keyI(QEvent::KeyPress, Qt::Key_I, Qt::NoModifier);
    QKeyEvent keyP(QEvent::KeyPress, Qt::Key_P, Qt::NoModifier);
    QApplication::sendEvent(widget, &keyI);
    QApplication::sendEvent(widget, &keyP);
    if (widget->selection().keys != QSet<int>({Qt::Key_I, Qt::Key_P}))
        std::fprintf(stderr, "captured %s focus %s\n", qPrintable(widget->selection().label()),
                     qPrintable(QApplication::focusWidget()->objectName()));
    assert(widget->selection().keys == QSet<int>({Qt::Key_I, Qt::Key_P}));
    std::puts("PASS: chord recognition, overlap, modifiers, hold/jog, native-profile transfer and assembled keyboard "
              "editor flow");
}
