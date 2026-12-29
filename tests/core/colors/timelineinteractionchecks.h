// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include "assignmentdocumentfixture.h"

namespace OpenGateTest {
template<class Check>
void timelineInteractionChecks(Check check)
{
    using namespace Unbound;
    struct CountingDocument : AssignmentDocumentFixture {
        CountingDocument() : AssignmentDocumentFixture(QStringLiteral("/dev/null")) {}
        int reads = 0;
        Read read(QGraphicsObject *clip) override {
            ++reads;
            return AssignmentDocumentFixture::read(clip);
        }
    } document;
    QGraphicsScene scene;
    QGraphicsView view(&scene);
    view.setAttribute(Qt::WA_DontShowOnScreen);
    view.resize(800, 480);
    const auto add = [&](int index) {
        auto clip = new UiTiClipContainer;
        clip->setProperty("fixtureNativeId", QString::number(index));
        clip->setPos(index * 245, 0);
        scene.addItem(clip);
        return clip;
    };
    for (int i = 0; i < 1500; ++i) add(i);
    view.show();
    auto preview = TimelineClipColorPreview::ensure(&view, nullptr, &document);
    TimelineViewportFixture::settle();
    QElapsedTimer ready;
    ready.start();
    while (document.reads < 1500 && ready.elapsed() < 1000) QApplication::processEvents();
    check(preview && document.reads == 1500, "initial timeline reads each live clip once");
    document.reads = 0;
    QElapsedTimer timer;
    timer.start();
    for (int i = 0; i < 12; ++i) {
        NativeCommandActivity::shared()->completed(i % 2 ? "shortcut:Space" : "native-timeline-input");
        QApplication::processEvents();
        QApplication::processEvents();
    }
    std::fprintf(stderr, "12 timeline inputs on 1500 clips: %d reads, %.2f ms\n",
                 document.reads, timer.nsecsElapsed() / 1e6);
    check(document.reads == 0, "ordinary timeline input does not reload the document");
    auto added = add(1500);
    added->setSelected(true);
    NativeCommandActivity::shared()->completed("native-timeline-input");
    TimelineViewportFixture::settle();
    check(document.reads == 1, "new clip receives its document assignment without rereading other clips");
}
}
