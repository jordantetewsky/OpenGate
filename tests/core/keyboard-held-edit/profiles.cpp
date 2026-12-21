// SPDX-License-Identifier: MIT
#include "../../../src/core/keyboardheldeditprofiles.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);QTemporaryDir directory;assert(directory.isValid());
    const auto file=directory.filePath("HeldEdit.json");
    Unbound::KeyboardHeldEditProfiles profiles(file);
    using Operation=Unbound::KeyboardHeldEditSession::Operation;
    const QKeySequence hold(Qt::Key_R),chord(Qt::Key_E);
    assert(profiles.assignHold("Cutting",hold,Operation::Roll).isEmpty());
    assert(profiles.assignChord("Cutting",hold,chord,"extendEdit","Extend Edit to Playhead").isEmpty());
    assert(profiles.assignHold("Trimming",hold,Operation::TrimIn).isEmpty());
    Unbound::KeyboardHeldEditProfiles restored(file);
    assert(restored.binding("Cutting",hold).operation==Operation::Roll);
    assert(restored.binding("Cutting",hold).chords.at(Qt::Key_E)=="extendEdit");
    assert(restored.binding("Trimming",hold).operation==Operation::TrimIn);
    assert(restored.binding("Trimming",hold).chords.empty());
    assert(restored.removeChord("Cutting",hold,chord).isEmpty());
    assert(restored.binding("Cutting",hold).chords.empty());
    assert(restored.removeHold("Cutting",hold).isEmpty());
    assert(Unbound::KeyboardHeldEditProfiles(file).binding("Trimming",hold).operation==Operation::TrimIn);
    std::puts("Keyboard held-edit per-preset chords and clear fixtures passed");
}
