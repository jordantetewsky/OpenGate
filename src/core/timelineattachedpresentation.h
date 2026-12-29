// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QApplication>
#include <QAction>
#include <QJsonObject>
#include <QLayout>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <optional>
#include <algorithm>
#include <utility>
#include <functional>
#include "diagnostics.h"

namespace Unbound {
// Retain intended toolbar/tab presentation across native page transitions. Only
// known descendants of the leased Timeline are reconciled; native choices and
// outer panel/group visibility are never toggled or reset.
class TimelineAttachedPresentation : public QObject {
public:
    TimelineAttachedPresentation() {
        settled.setSingleShot(true); settled.setInterval(250);
        remember.setSingleShot(true); remember.setInterval(250);
        connect(&settled, &QTimer::timeout, this, [this] { reconcile(); });
        connect(&remember, &QTimer::timeout, this, [this] { sample(); });
    }
    ~TimelineAttachedPresentation() override { release(); }
    void attach(QWidget *timeline, QWidget *nativePage) {
        if (!timeline || timeline->objectName() != "frameConformTimelines" || !nativePage || root == timeline)
            return;
        release(); root = timeline; page = nativePage;
        root->installEventFilter(this); page->installEventFilter(this);
        collect(toolbar, root->findChild<QWidget *>("frameEditToolbarTop"));
        if (toolbar.leaf && !toolbar.wanted) toolbar.wanted = visibleIntent(toolbar);
        wire();
    }
    void release() {
        settled.stop(); remember.stop();
        if (root) root->removeEventFilter(this);
        if (page) page->removeEventFilter(this);
        for (const auto &connection : connections) disconnect(connection);
        connections.clear(); wired.clear();
        toolbar.path.clear(); strips.clear();
        root = nullptr; page = nullptr;
    }
    QJsonObject snapshot() const {
        QJsonObject result;
        if (toolbar.wanted) result["timeline_toolbar_visible"] = *toolbar.wanted;
        if (tabsVisible) result["timeline_tabs_visible"] = *tabsVisible;
        return result;
    }
    void restoreState(const QJsonObject &saved) {
        if (saved.contains("timeline_toolbar_visible")) toolbar.wanted = saved["timeline_toolbar_visible"].toBool();
        if (saved.contains("timeline_tabs_visible")) tabsVisible = saved["timeline_tabs_visible"].toBool();
        reconcile();
    }
    void pageReturned() {
        if (page && page->isVisible() && !settled.isActive()) { wire(); settled.start(); }
    }
protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (object == page) {
            if (event->type() == QEvent::Hide) { settled.stop(); remember.stop(); }
            if (event->type() == QEvent::Show) pageReturned();
        }
        if (object == root && event->type() == QEvent::ChildAdded)
            QTimer::singleShot(0, this, [this] { if (root) wire(); });
        return false;
    }
private:
    struct Node { QPointer<QWidget> widget; int minimum, maximum; };
    struct Band { QPointer<QWidget> leaf; QList<Node> path; std::optional<bool> wanted; };
    void collect(Band &band, QWidget *leaf) {
        band.leaf = leaf;
        band.path.clear();
        for (auto widget = band.leaf.data(); widget && widget != root; widget = widget->parentWidget())
            band.path.append({widget, widget->minimumHeight(), widget->maximumHeight()});
    }
    static bool visibleIntent(const Band &band) {
        if (!band.leaf) return false;
        for (const auto &node : band.path) if (node.widget && node.widget->isHidden()) {
            const auto name = node.widget->objectName();
            if (!name.startsWith("unbound") && !name.startsWith("openGate")) return false;
        }
        return true;
    }
    void sample() {
        if (!root || !page || !page->isVisible() || settled.isActive()) return;
        wire();
        const auto tools=visibleIntent(toolbar);
        const auto strip=strips.isEmpty()?tabsVisible:std::optional<bool>(std::any_of(
            strips.cbegin(),strips.cend(),[](const Band &band){return visibleIntent(band);}));
        const bool different=toolbar.wanted!=tools || tabsVisible!=strip;
        toolbar.wanted = tools; tabsVisible = strip;
        if (different && changed) changed();
    }
    void wire() {
        if(!root)return;
        if(!toolbar.leaf) { collect(toolbar,root->findChild<QWidget *>("frameEditToolbarTop"));if(toolbar.leaf&&!toolbar.wanted)toolbar.wanted=visibleIntent(toolbar); }
        const auto holders=root->findChildren<QWidget *>("timelineTabsHolder");
        QList<Band> current;
        for(auto *holder:holders) {
            auto found=std::find_if(strips.cbegin(),strips.cend(),
                [holder](const Band &band){return band.leaf==holder;});
            Band band;
            if(found!=strips.cend())band=*found;
            else {
                collect(band,holder);
                // The splitter owns pane visibility. Restore only the header.
                for(int i=0;i<band.path.size();++i) {
                    auto *node=band.path[i].widget.data();
                    if(node && node->parentWidget() &&
                       (node->parentWidget()->objectName()=="timelineViewsSplitter" ||
                        node->parentWidget()->objectName()=="openGateFloatingTimeline")) {
                        band.path=band.path.mid(0,i);
                        break;
                    }
                }
            }
            current.append(band);
        }
        strips=std::move(current);
        if(!tabsVisible && !strips.isEmpty())tabsVisible=visibleIntent(strips.first());
        auto intent = [this] { if (page && page->isVisible() && !settled.isActive()) remember.start(); };
        for (auto action : root->findChildren<QAction *>()) if (!wired.contains(action)) {
            wired.insert(action);
            if(action->isCheckable() && (action->objectName()=="TimelineViewOptions_showStackedTimelines" ||
               action->text().remove('&')=="Display Stacked Timelines")) {
                connections.append(connect(action,&QAction::triggered,this,[this](bool shown){
                    tabsVisible=shown;
                    wire();
                    for(auto &band:strips) {
                        band.wanted=shown;
                        apply(band);
                    }
                    if(changed)changed();
                }));
            }
            connections.append(connect(action, &QAction::triggered, this, intent));
            connections.append(connect(action, &QObject::destroyed, this, [this, action] { wired.remove(action); }));
        }
        for (auto button : root->findChildren<QAbstractButton *>()) if (!wired.contains(button)) {
            wired.insert(button);
            connections.append(connect(button, &QAbstractButton::clicked, this, intent));
            connections.append(connect(button, &QObject::destroyed, this, [this, button] { wired.remove(button); }));
        }
    }
    QWidget *collapseTarget(const Band &band) const {
        for (const auto &node : band.path) if (node.widget) {
            const auto name = node.widget->objectName();
            if (name == "unboundNativePanelPosition_frameEditToolbarTop") return node.widget;
            if (name == "frameHeaderContainer" && (!toolbar.leaf || !node.widget->isAncestorOf(toolbar.leaf))) return node.widget;
        }
        return band.leaf;
    }
    void apply(const Band &band) {
        if (!band.leaf || !band.wanted) return;
        if (!*band.wanted) {
            if (auto target = collapseTarget(band)) target->hide();
            return;
        }
        for (auto it = band.path.crbegin(); it != band.path.crend(); ++it) if (it->widget) {
            if (it->widget->maximumHeight() == 0 && it->maximum > 0) {
                it->widget->setMaximumHeight(it->maximum);
                it->widget->setMinimumHeight(it->minimum);
            }
            it->widget->show();
        }
    }
    void reconcile() {
        if (!root || !page || !page->isVisible()) return;
        wire();
        QPointer<QWidget> focus=QApplication::focusWidget(), active=QApplication::activeWindow();
        apply(toolbar);
        for(auto &band:strips) {
            band.wanted=tabsVisible;
            apply(band);
        }
        if (root->layout()) { root->layout()->invalidate(); root->layout()->activate(); }
        if(focus && focus->isVisible() && QApplication::activeWindow()==active)focus->setFocus(Qt::OtherFocusReason);
        logEvent("timeline.attached.presentation", {{"toolbar", toolbar.wanted.value_or(false)},
            {"tabs", tabsVisible.value_or(false)}, {"native_choice_reset", false}});
    }
public:
    std::function<void()> changed;
private:
    QPointer<QWidget> root, page;
    Band toolbar;
    QList<Band> strips;
    std::optional<bool> tabsVisible;
    QTimer settled, remember;
    QSet<QObject *> wired;
    QList<QMetaObject::Connection> connections;
};
}
