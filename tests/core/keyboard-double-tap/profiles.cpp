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
    assert(restored.intervalMs("Other")==120);
    assert(restored.keyIntervalMs("Editing","R")==120 && restored.keyIntervalMs("Mixing","R")==120);
    assert(restored.assign("Editing",QKeySequence(Qt::Key_T),"editTwo","Edit two").isEmpty());
    assert(restored.keyIntervalMs("Editing","T")==100);
    auto perKey=restored.keyIntervals("Editing");perKey["R"]=180;
    assert(restored.replace("Editing",restored.assignments("Editing"),150,perKey).isEmpty());
    assert(restored.keyIntervalMs("Editing","R")==180 && restored.keyIntervalMs("Editing","T")==100);
    assert(restored.intervalMs("Mixing")==260 && restored.keyIntervalMs("Mixing","R")==120);
    assert(restored.remove("Editing",QKeySequence(Qt::Key_T)).isEmpty());
    assert(!restored.keyIntervals("Editing").contains("T"));
    assert(restored.assignments("Editing")["R"].toObject()["command"]=="editOne");
    assert(restored.assignments("Mixing")["R"].toObject()["command"]=="audioTwo");
    assert(restored.remove("Editing",key).isEmpty());
    assert(restored.assignments("Editing").isEmpty());
    assert(restored.assignments("Mixing").size()==1);
    assert(restored.clear("Mixing").isEmpty());
    assert(Unbound::KeyboardDoubleTapProfiles(file).assignments("Mixing").isEmpty());
    assert(Unbound::KeyboardDoubleTapProfiles(file).intervalMs("Editing")==150);
    const auto legacy=directory.filePath("Legacy.json");
    assert(Unbound::AtomicJsonFile::write(legacy,{{"version",1},{"presets",QJsonObject{{"Legacy",QJsonObject{{"R",QJsonObject{{"command","editOne"},{"label","Edit one"}}}}}}},{"timingMs",QJsonObject{{"Legacy",210}}}}));
    Unbound::KeyboardDoubleTapProfiles migrated(legacy);assert(migrated.keyIntervalMs("Legacy","R")==210);
    assert(migrated.setIntervalMs("Legacy",120).isEmpty());
    assert(Unbound::KeyboardDoubleTapProfiles(legacy).keyIntervalMs("Legacy","R")==210);
    std::puts("Keyboard Double Tap preset isolation and clear fixtures passed");
}
