// SPDX-License-Identifier: MIT
#include "../../../src/core/keyboarddoubletapprofiles.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QTemporaryDir directory;assert(directory.isValid());
    const auto file=directory.filePath("DoubleTap.json");
    Unbound::KeyboardDoubleTapProfiles profiles(file);
    const QKeySequence key(Qt::Key_R);
    assert(profiles.assign("Editing",key,"editOne","Edit one").isEmpty());
    assert(profiles.assign("Mixing",key,"audioTwo","Audio two").isEmpty());
    assert(profiles.setIntervalMs("Editing",100).isEmpty());
    assert(profiles.setIntervalMs("Mixing",260).isEmpty());
    assert(!profiles.setIntervalMs("Editing",10).isEmpty());
    Unbound::KeyboardDoubleTapProfiles restored(file);
    assert(restored.intervalMs("Editing")==100 && restored.intervalMs("Mixing")==260);
    assert(restored.intervalMs("Other")==180);
    assert(restored.assignments("Editing")["R"].toObject()["command"]=="editOne");
    assert(restored.assignments("Mixing")["R"].toObject()["command"]=="audioTwo");
    assert(restored.remove("Editing",key).isEmpty());
    assert(restored.assignments("Editing").isEmpty());
    assert(restored.assignments("Mixing").size()==1);
    assert(restored.clear("Mixing").isEmpty());
    assert(Unbound::KeyboardDoubleTapProfiles(file).assignments("Mixing").isEmpty());
    assert(Unbound::KeyboardDoubleTapProfiles(file).intervalMs("Editing")==100);
    std::puts("Keyboard Double Tap preset isolation and clear fixtures passed");
}
