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
// A native-style custom-painted keyboard deliberately retaining the last red
// selection even when the chord inventory selects a different combination.
class PaintedChordKeyboard : public UiKeyboardLayout {
  public:
    using UiKeyboardLayout::UiKeyboardLayout;
    void selectKey(int key, int mods) {
        last = key;
        update();
        UiKeyboardLayout::selectKey(key, mods);
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(40, 40, 46));
        const int counts[] = {21, 21, 21, 17, 17, 12};
        for (int row = 0; row < 6; ++row)
            for (int column = 0; column < counts[row]; ++column) {
                const bool red =
                    row == 2 && ((column == 8 && last == Qt::Key_I) || (column == 9 && last == Qt::Key_O) ||
                                 (column == 10 && last == Qt::Key_P));
                p.setPen(QPen(red ? QColor(240, 35, 35) : QColor(8, 8, 8), 2));
                p.setBrush(QColor(58, 60, 66));
                p.drawRoundedRect(QRect(147 + column * 42, 8 + row * 40, 36, row == 0 ? 18 : 32), 3, 3);
            }
    }

  private:
    int last = 0;
};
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
    QImage nativeStroke(800, 160, QImage::Format_RGB32);
    nativeStroke.fill(QColor(45, 45, 50));
    nativeStroke.setPixelColor(200, 30, QColor(240, 35, 35));
    nativeStroke.setPixelColor(220, 30, QColor(118, 64, 61));
    const auto neutral = KeyboardLayerArtwork::neutralSelectionStroke(nativeStroke);
    assert(neutral.pixelColor(200, 30) == QColor(12, 12, 14));
    assert(neutral.pixelColor(220, 30) == QColor(12, 12, 14));
    assert(neutral.pixelColor(201, 30).alpha() == 0);
    const auto blue = KeyboardLayerArtwork::blueSelectionStroke(nativeStroke);
    assert(blue.pixelColor(200, 30).blue() > blue.pixelColor(200, 30).red());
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
    assert(input.awaitingKey(Qt::SHIFT|Qt::Key_I) && !input.awaitingKey(Qt::Key_I));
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
    auto *keyboard = new PaintedChordKeyboard(&editor);
    keyboard->setGeometry(0, 0, 1250, 248);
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
    auto *doubleButton = keyboard->findChild<QPushButton *>("openGateKeyboardDoubleTapSelector");
    assert(doubleButton && !doubleButton->geometry().intersects(button->geometry()));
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
    button->click();keyboard->selectKey(Qt::Key_O,0);button->click();app.processEvents();
    assert(widget->selection().keys==pair.keys && inventory->currentItem() && browser->selectedCommand()=="markResetInOut");
    QKeyEvent shiftDown(QEvent::KeyPress,Qt::Key_Shift,Qt::ShiftModifier),shiftUp(QEvent::KeyRelease,Qt::Key_Shift,Qt::NoModifier);
    QApplication::sendEvent(widget,&shiftDown);QApplication::sendEvent(widget,&shiftUp);
    assert(widget->selection().modifiers==0 && widget->selection().keys==pair.keys);
    auto *delay=widget->findChild<QSpinBox *>("keyboardChordWindow");
    assert(delay && delay->suffix()==" ms" && delay->width()>=delay->fontMetrics().horizontalAdvance("250 ms")+36);
    keyboard->selectKey(Qt::Key_P, 0);
    assert(widget->selection().keys == triple.keys);
    inventory->itemClicked(inventory->topLevelItem(0), 0);
    assert(widget->selection().keys == pair.keys && browser->selectedCommand() == "markResetInOut");
    QApplication::processEvents();
    const auto rendered = keyboard->grab().toImage();
    // Native P remains selected internally, but the overlay must show only I/O.
    int strayRed = 0, yellowI = 0, yellowO = 0;
    const qreal ratio = rendered.devicePixelRatio();
    for (int y = qRound(78 * ratio); y < qRound(126 * ratio); ++y)
        for (int x = qRound(145 * ratio); x < rendered.width(); ++x) {
            const auto pixel = rendered.pixelColor(x, y);
            if (pixel.red() > 100 && pixel.green() < pixel.red() * .55 && pixel.blue() < pixel.red() * .55)
                ++strayRed;
            if (pixel.red() > 210 && pixel.green() > 140 && pixel.blue() < 120) {
                if (x >= qRound(480 * ratio) && x < qRound(521 * ratio))
                    ++yellowI;
                if (x >= qRound(522 * ratio) && x < qRound(563 * ratio))
                    ++yellowO;
            }
        }
    assert(strayRed == 0 && yellowI > 0 && yellowO > 0);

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
    QApplication::processEvents();
    const auto nonAdjacent = keyboard->grab().toImage();
    const qreal deviceRatio = nonAdjacent.devicePixelRatio();
    const auto unrelated = nonAdjacent.pixelColor(qRound(543 * deviceRatio), qRound(89 * deviceRatio));
    assert(unrelated.green() < 140); // O is not part of the selected I+P chord.
    doubleButton->click();
    QApplication::processEvents();
    const auto blueLayer = keyboard->grab().toImage();
    int amberPixels = 0;
    for (int y = qRound(78 * deviceRatio); y < qRound(126 * deviceRatio); ++y)
        for (int x = qRound(145 * deviceRatio); x < blueLayer.width(); ++x) {
            const auto pixel = blueLayer.pixelColor(x, y);
            if (pixel.red() > 210 && pixel.green() > 140 && pixel.blue() < 120)
                ++amberPixels;
        }
    assert(amberPixels == 0);

    std::puts("PASS: chord recognition, overlap, modifiers, hold/jog, native-profile transfer and assembled keyboard "
              "editor flow");
}
