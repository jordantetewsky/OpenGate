// SPDX-License-Identifier: MIT
#include "../../core/input-customization/runtimebindingchecks.h"
#include "../../../src/core/speededitorprofiles.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cstdio>

int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);int failures=0;
    const auto check=[&](bool passed,const char *message){if(!passed){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    OpenGateTest::checkRuntimeBindings(check);
    using namespace Unbound;
    using Runtime=SpeedEditorRuntimeBindings;
    QTemporaryDir directory;check(directory.isValid(),"temporary profile location exists");
    SpeedEditorProfiles profiles(directory.path()+"/profiles.json");
    check(profiles.create("Runtime test").isEmpty(),"create profile through sole existing persistence owner");
    const auto initial=profiles.saved(profiles.activeId());
    check(profiles.assign("cam_7","press",{{"command","viewZoomSubZoomOut"}}).isEmpty(),"edit draft through existing profile owner");
    check(Runtime(profiles.saved(profiles.activeId())).resolve("cam_7","press").kind==Runtime::Kind::Native,
        "recoverable draft does not alter committed runtime snapshot");
    check(profiles.save().isEmpty(),"save commits assignments");
    Runtime committed(profiles.saved(profiles.activeId()));
    check(committed.resolve("cam_7","press").commandId=="viewZoomSubZoomOut","saved selected button becomes runtime binding");
    check(Runtime(initial).resolve("cam_7","press").kind==Runtime::Kind::Native,"previous runtime snapshot remains immutable after save");
    check(profiles.assign("cam_7","press",{{"disabled",true}}).isEmpty() && profiles.save().isEmpty(),"save subsequent disabled state");
    check(committed.resolve("cam_7","press").kind==Runtime::Kind::Command &&
        Runtime(profiles.saved(profiles.activeId())).resolve("cam_7","press").kind==Runtime::Kind::Disabled,
        "publication replaces immutable snapshot rather than mutating readers");
    check(profiles.select(SpeedEditorProfile::nativeId()).isEmpty() &&
        Runtime(profiles.saved(profiles.activeId())).resolve("cam_7","press").kind==Runtime::Kind::Native,
        "switching back to native profile removes custom runtime binding");
    std::printf("speed editor runtime binding failures=%d\n",failures);return failures?1:0;
}
