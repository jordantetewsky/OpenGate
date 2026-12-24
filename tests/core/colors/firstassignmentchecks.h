// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentdocumentfixture.h"
#include "../workspace-callers/timelineviewportfixtures.h"
#include "../../../src/core/timelineclipcolorpreview.h"

namespace OpenGateTest {
// Exercise the shared selection path with a mixed population of native record
// states. The fixture names identify the intended live acceptance cases.
template<class Check>
void firstAssignmentChecks(Check check, const QString &directory, const Unbound::ColorPreset &paint) {
    AssignmentDocumentFixture document(directory + "/mixed-clip-project.json");
    const QString multicamId = "timeline/multicam";
    const QString compoundId = "timeline/compound";
    document.clipsWithoutRecords = {multicamId, compoundId};
    QGraphicsScene scene;
    QGraphicsView view(&scene);
    view.setAttribute(Qt::WA_DontShowOnScreen);
    view.resize(800, 500);
    const auto add = [&](const QString &id, int y) {
        auto clip = new UiTiClipContainer;
        clip->setProperty("fixtureNativeId", id);
        clip->setPos(0, y);
        scene.addItem(clip);
        clip->setSelected(true);
        return clip;
    };
    auto ordinary = add("timeline/video", 0);
    auto multicam = add(multicamId, 100);
    auto compound = add(compoundId, 200);
    auto unresolved = add({}, 300);
    view.show();
    auto preview = Unbound::TimelineClipColorPreview::ensure(&view, nullptr, &document);
    const auto display = Unbound::TimelineClipColorBindings::find(&view);
    check(preview->applySelected(paint) == 0 && document.history.count() == 0 &&
          document.records.isEmpty() && display->regions().isEmpty(),
          "one unverified target blocks a mixed apply without partial writes or pixels");
    unresolved->setSelected(false);
    check(preview->applySelected(paint) == 3 && document.history.count() == 1 &&
          display->regions().size() == 3,
          "one palette operation covers existing and missing native records together");
    const auto first = document.read(ordinary);
    const auto second = document.read(multicam);
    const auto third = document.read(compound);
    check(first.present && second.present && third.present &&
          first.bytes == second.bytes && first.bytes == third.bytes &&
          first.nativeColor == second.nativeColor && first.nativeColor == third.nativeColor,
          "all three targets receive the exact same paint and fallback on separate records");
    document.history.undo();
    TimelineViewportFixture::settle();
    check(document.read(ordinary).nativeColor == "ClipColorBlue" &&
          document.read(multicam).needsNativeRecord && document.read(compound).needsNativeRecord &&
          display->regions().isEmpty(),
          "Undo restores the existing record and both absent-record states");
    check(preview->assignNative("Purple")==3 && document.history.index()==1 &&
          document.read(multicam).nativeColor=="ClipColorPurple" &&
          document.read(compound).nativeColor=="ClipColorPurple" && !document.read(ordinary).present,
          "stock swatches fill missing native records in one transaction");
    document.history.undo();
    check(document.read(multicam).needsNativeRecord && document.read(compound).needsNativeRecord,
          "stock Undo removes the newly created native records");
    check(preview->applySelected(paint)==3,"restore mixed custom assignment");
    document.history.undo();
    document.history.redo();
    TimelineViewportFixture::settle();
    check(document.read(multicam).bytes == second.bytes && document.read(compound).bytes == third.bytes &&
          display->regions().size() == 3,
          "Redo restores exact compound and multicam fixture paints");
}
} // namespace OpenGateTest
