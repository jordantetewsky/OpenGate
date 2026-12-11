// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentdocumentfixture.h"
#include "../workspace-callers/timelineviewportfixtures.h"
#include "../../../src/core/nativetimelineclippaint.h"
#include <QStackedWidget>

namespace OpenGateTest {
template<class Check>
void visiblePagePaintChecks(Check check, const QString &directory, const Unbound::ColorPreset &paint) {
    AssignmentDocumentFixture document(directory + "/page-paint-project.json");
    Unbound::sessionClipColorAssignmentBackend() = &document;
    QWidget main;
    main.setObjectName("UiMainWindow");
    main.setAttribute(Qt::WA_DontShowOnScreen);
    main.resize(640, 360);
    QStackedWidget pages(&main);
    pages.resize(main.size());
    Unbound::NativeTimelineClipPaintDiscovery discovery(&main);
    const auto makePage = [&](const char *name, const char *scope, bool fairlight) {
        auto page = new QWidget(&pages);
        page->setObjectName(name);
        auto layout = new QVBoxLayout(page);
        auto container = new QWidget(page);
        container->setObjectName(scope);
        auto content = new QVBoxLayout(container);
        auto view = fairlight ? new UiFLTimelineView(container) : new QGraphicsView(container);
        view->setObjectName(fairlight ? "FL Timeline" : "fixtureColorClipView");
        auto scene = new QGraphicsScene(view);
        view->setScene(scene);
        auto clip = new UiTiClipContainer;
        clip->setProperty("fixtureNativeId", "same-native-clip");
        scene->addItem(clip);
        content->addWidget(view);
        layout->addWidget(container);
        pages.addWidget(page);
        return qMakePair(view, clip);
    };
    const auto edit = makePage("WStackPage_Conform", "frameConformTimelines", false);
    edit.first->setObjectName("m_TiTimelineView");
    const auto audio = makePage("WStackPage_Audio", "audioTracks", true);
    const auto color = makePage("WStackPage_Color", "frameThumbnailView", false);
    main.show();
    edit.second->setSelected(true);
    auto editPreview = Unbound::TimelineClipColorPreview::ensure(edit.first);
    check(editPreview->applySelected(paint) == 1, "Edit commits a paint once for the native instance");
    const auto assigned = document.read(edit.second);
    const auto verifyPage = [&](int index, QGraphicsView *view, QGraphicsObject *clip) {
        pages.setCurrentIndex(index);
        TimelineViewportFixture::settle();
        const auto overlay = view->viewport()->findChild<QWidget *>("openGateNativeClipPaint");
        const auto bindings = Unbound::TimelineClipColorBindings::find(view);
        check(overlay && overlay->isVisible() && bindings && bindings->presetId(clip) == paint.id &&
              document.read(clip).bytes == assigned.bytes && document.history.count() == 1,
              "visible page reuses the exact native clip paint with no new history event");
    };
    verifyPage(1, audio.first, audio.second);
    verifyPage(2, color.first, color.second);
    verifyPage(0, edit.first, edit.second);
    Unbound::sessionClipColorAssignmentBackend().clear();
}
} // namespace OpenGateTest
