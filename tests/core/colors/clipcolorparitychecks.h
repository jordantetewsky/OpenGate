// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentdocumentfixture.h"
#include "../workspace-callers/clipcolorpoolfixture.h"
#include "../workspace-callers/timelineviewportfixtures.h"
#include "../../../src/core/clipcolorpreviewcommands.h"
#include "../../../src/core/panelcommandcatalog.h"

namespace OpenGateTest {
template<class Check>
void clipColorParityChecks(Check check, const QString &directory, Unbound::ColorPalette &palette,
                           const Unbound::ColorPreset &paint) {
    using namespace Unbound;
    struct SourceDocument : AssignmentDocumentFixture {
        using AssignmentDocumentFixture::AssignmentDocumentFixture;
        Read source;
        int writes = 0;
        std::optional<Selection> documentSelection(QWidget *origin) override {
            auto view = qobject_cast<QTreeView *>(origin);
            if (!view || !view->currentIndex().isValid()) return {};
            const QPersistentModelIndex index = view->currentIndex();
            Selection result;
            result.records.append(source);
            result.surface = view;
            result.valid = [view = QPointer<QTreeView>(view), index] {
                return view && index.isValid() && view->currentIndex() == index;
            };
            result.apply = [this](const QByteArray &bytes, const QString &native, const QString &) {
                source = {true, true, bytes, native};
                ++writes;
                return true;
            };
            return result;
        }
    } document(directory + "/color-parity.json");
    document.source.available = true;
    QWidget main;
    main.setObjectName("UiMainWindow");
    main.setAttribute(Qt::WA_DontShowOnScreen);
    main.resize(800, 600);
    main.show();
    PanelCommandCatalog commands(&main, [] { return true; });
    ClipColorPreviewCommands colors(&main, &commands, [] {}, false, &palette, &document);
    for (const QString &panel : {QString("frameEditPageMediaPool"), QString("frameAudioPanelMediaPoolContainer")}) {
        QWidget page(&main);
        page.setObjectName(panel.startsWith("frameAudio") ? "WStackPage_Audio" : "WStackPage_Conform");
        page.resize(main.size());
        page.show();
        ClipColorPoolFixture pool(&page);
        pool.root.setObjectName(panel);
        QMenu menu;
        menu.setAttribute(Qt::WA_DontShowOnScreen);
        menu.setTitle("Clip Color");
        QAction *stock = menu.addAction("Orange");
        stock->setObjectName("markSetClipColorOrange");
        const auto show = [&] {
            QContextMenuEvent click(QContextMenuEvent::Mouse, QPoint(12, 16));
            QApplication::sendEvent(&pool.view, &click);
            menu.popup(QPoint(120, 140));
            TimelineViewportFixture::settle();
            for (auto action : menu.actions())
                if (action->property("openGateCommandId").toString().endsWith("." + paint.id))
                    return action;
            return static_cast<QAction *>(nullptr);
        };
        auto swatch = show();
        check(swatch && swatch->isVisible() && swatch->isEnabled() && menu.actions().contains(stock),
              "Media Pool Clip Color exposes the shared palette beside native colors");
        const int before = document.writes;
        if (swatch) swatch->trigger();
        menu.hide();
        TimelineViewportFixture::settle();
        auto stored = ClipColorAssignment::decode(document.source.bytes);
        check(document.writes == before + 1 && stored && stored->paint == paint,
              "source selection receives the complete paint once");
        swatch = show();
        check(swatch && swatch->isChecked(), "the other page reads the same selected source paint");
        pool.view.setCurrentIndex(pool.model.index(1, 0));
        if (swatch) swatch->trigger();
        menu.hide();
        TimelineViewportFixture::settle();
        check(document.writes == before + 1, "a changed selection cancels the queued source action");
        QApplication::setActiveWindow(&main);
        pool.view.setFocus();
        TimelineViewportFixture::settle();
        check(QApplication::focusWidget() == &pool.view, "pool view has keyboard focus");
        check(PanelCommandContext::blocked().isEmpty(), "pool menu has released its keyboard grab");
        check(pool.view.currentIndex().isValid(), "pool selection is still current");
        const auto open = [&] {
            return ClipColorSelector::invokeHeld(Qt::Key_P, [&] {
                return commands.invoke("clip-color.selector", "fixture");
            });
        };
        check(open() && ClipColorSelector::active(), "held selector opens from the focused Media Pool");
        if (auto picker = ClipColorSelector::active()) {
            picker->advance(1);
            pool.view.setCurrentIndex(pool.model.index(0, 0));
            ClipColorSelector::releaseHeld(Qt::Key_P);
            check(document.writes == before + 1, "changed pool selection cannot receive the previous preview");
        }
        pool.view.setFocus();
        check(open() && ClipColorSelector::active(), "Media Pool selector can reopen");
        if (auto picker = ClipColorSelector::active()) {
            picker->advance(1);
            ClipColorSelector::releaseHeld(Qt::Key_P);
            check(document.writes == before + 2 && ClipColorAssignment::decode(document.source.bytes),
                  "release saves a source default once even for a stock swatch");
        }
        document.source = {true, true, ClipColorAssignment{paint, ClipColorFallback::nearest(paint)}.encode(),
                           ClipColorFallback::nearest(paint)};
    }

    QGraphicsScene scene;
    QGraphicsView view(&scene);
    view.setAttribute(Qt::WA_DontShowOnScreen);
    view.resize(800, 480);
    view.show();
    const auto add = [&](const QString &id, int y) {
        auto clip = new UiTiClipContainer;
        clip->setProperty("fixtureNativeId", id);
        clip->setPos(0, y);
        scene.addItem(clip);
        document.records.insert(id, document.source);
        return clip;
    };
    auto original = add("original", 0);
    const auto stored = document.records.value("original");
    document.records["original"] = {true, false, {}, {}, false, {}, stored.bytes};
    auto preview = TimelineClipColorPreview::ensure(&view, &palette, &document);
    TimelineViewportFixture::settle();
    auto display = TimelineClipColorBindings::find(&view);
    QMouseEvent move(QEvent::MouseMove, QPointF(30, 30), Qt::NoButton, Qt::LeftButton, Qt::AltModifier);
    QApplication::sendEvent(view.viewport(), &move);
    auto copy = add("copy", 100);
    TimelineViewportFixture::settle();
    check(preview && display->presetId(original) == paint.id && display->presetId(copy) == paint.id,
          "the duplicate receives paint during Option-drag without a zoom or resize");
    QMouseEvent release(QEvent::MouseButtonRelease, QPointF(30, 30), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(view.viewport(), &release);
    TimelineViewportFixture::settle();
    check(display->presetId(copy) == paint.id && document.history.count() == 0,
          "release preserves the duplicate paint without a second history edit");
    document.records["original"].nativeColor = "ClipColorBlue";
    preview->reload();
    check(display->presetId(original).isEmpty() && display->presetId(copy) == paint.id,
          "a native timeline override takes precedence over the source default");
    document.records["original"].nativeColor.clear();
    preview->reload();
    check(display->presetId(original) == paint.id, "clearing a timeline override restores source inheritance");
}
} // namespace OpenGateTest
