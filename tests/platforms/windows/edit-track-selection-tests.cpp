// SPDX-License-Identifier: MIT
#include "../../../src/platforms/windows/edittrackselection.h"
#include "../../../src/core/panelcontentscale.h"
#include "../../core/workspace-callers/timelineviewportfixtures.h"
#include "../../core/workspace-callers/timelinecontentscalechecks.h"
#include <algorithm>
#include <cstdio>

using Button = Unbound::TimelineLaneSelectionButton;

static QVector<Button *> selectors(QWidget &surface) {
    QVector<Button *> result;
    for (auto child : surface.findChildren<QAbstractButton *>(QString(), Qt::FindDirectChildrenOnly))
        if (auto button = dynamic_cast<Button *>(child); button && button->isVisible())
            result.append(button);
    std::sort(result.begin(), result.end(), [](auto left, auto right) {
        return left->geometry().top() < right->geometry().top();
    });
    return result;
}

static void pointer(Button &source, QEvent::Type type, QPoint global) {
    const auto button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
    const auto held = type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
    QMouseEvent event(type, source.mapFromGlobal(global), global, button, held, Qt::NoModifier);
    QApplication::sendEvent(&source, &event);
}

static bool sweep(QVector<Button *> buttons, bool selected) {
    if (buttons.size() != 3) return false;
    auto &source = *(selected ? buttons.front() : buttons.back());
    const auto target = selected ? buttons.back() : buttons.front();
    const auto start = source.mapToGlobal(source.rect().center());
    const auto end = target->mapToGlobal(target->rect().center()) + QPoint(260, 0);
    pointer(source, QEvent::MouseButtonPress, start);
    pointer(source, QEvent::MouseMove, end);
    if (std::any_of(buttons.cbegin(), buttons.cend(), [selected](const auto button) {
            return button->isChecked() != selected;
        })) return false;
    pointer(source, QEvent::MouseButtonRelease, end);
    return std::all_of(buttons.cbegin(), buttons.cend(), [selected](const auto button) {
        return button->isChecked() == selected;
    });
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    OpenGateTest::TimelineViewportFixture fixture;
    Unbound::WindowsEditTrackSelectionDiscovery discovery(&app);
    OpenGateTest::TimelineViewportFixture::settle();
    auto buttons = selectors(*fixture.view->viewport());
    if (!sweep(buttons, true) || !sweep(buttons, false)) {
        std::fprintf(stderr, "Windows Edit selector did not sweep both directions\n");
        return 1;
    }

    Unbound::PanelContentScale scale;
    scale.restoreState({{"interface_scale", 1.25}, {"timeline_header_width", 260.}});
    scale.apply(&fixture.timeline);
    OpenGateTest::TimelineViewportFixture::settle();
    auto presentation = dynamic_cast<Unbound::TimelineContentViewport *>(fixture.view->parentWidget());
    if (!presentation || !selectors(*fixture.view->viewport()).isEmpty() ||
        !sweep(selectors(*presentation->presentation()), true)) {
        std::fprintf(stderr, "Windows Edit selector did not move to the scaled presentation\n");
        return 2;
    }
    int failures = 0;
    OpenGateTest::timelineContentScaleChecks([&](bool ok, const char *message) {
        if (!ok) {
            ++failures;
            std::fprintf(stderr, "FAIL: %s\n", message);
        }
    });
    return failures ? 3 : 0;
}
