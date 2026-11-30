// SPDX-License-Identifier: MIT
#pragma once
#include <QLayout>
#include <QPointer>
#include <QWidget>

namespace Unbound {
// Reserve the existing title/header region in the current native layout without
// replacing that layout or taking ownership of any of its panels.
class WorkspaceHeaderClearance {
public:
    ~WorkspaceHeaderClearance() { release(); }
    void update(QWidget *page, int inset) {
        auto next = page && page->isVisible() ? page->layout() : nullptr;
        if (layout != next) {
            release();
            layout = next;
            if (layout) originalTop = appliedTop = layout->contentsMargins().top();
        }
        if (!layout) return;
        auto margins = layout->contentsMargins();
        // Respect a later native change instead of restoring over it.
        if (margins.top() != appliedTop) originalTop = margins.top();
        appliedTop = qMax(originalTop, inset);
        if (margins.top() != appliedTop) {
            margins.setTop(appliedTop);
            layout->setContentsMargins(margins);
        }
    }
    void release() {
        if (layout) {
            auto margins = layout->contentsMargins();
            if (margins.top() == appliedTop && appliedTop != originalTop) {
                margins.setTop(originalTop);
                layout->setContentsMargins(margins);
            }
        }
        layout = nullptr;
    }
    void abandonForQuit() { layout = nullptr; }
private:
    QPointer<QLayout> layout;
    int originalTop = 0, appliedTop = 0;
};
}
