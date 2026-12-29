// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QJsonObject>
#include <QMouseEvent>
#include <QTimer>
#include <memory>
#include <vector>
#include "nativepanelposition.h"
#include "panelancestry.h"
#include "timelinecontentviewport.h"
#include "timelinepanecontrols.h"

namespace Unbound {
// Reversible view leases and one retained header configuration across stacked
// Timelines. Focused adapters own drawing, geometry and input.
class TimelineContentScale : public QObject {
public:
    TimelineContentScale() {
        pending.setSingleShot(true);
        connect(&pending, &QTimer::timeout, this, [this] {
            if (root && !applying) apply(root, amount);
            resumePainting();
        });
    }
    ~TimelineContentScale() override { restore(); }
    void abandonForQuit() {
        pending.stop();
        clearWatch();
        changed={}; root=nullptr;
        for(auto &entry:entries) {
            if(entry->viewport)entry->viewport->changed={};
            entry->position.abandonForQuit();
        }
        entries.clear();
    }
    std::function<void()> changed;
    static QList<QGraphicsView *> surfaces(QWidget *root) {
        QList<QGraphicsView *> result;
        if (root) for (auto view : root->findChildren<QGraphicsView *>("m_TiTimelineView"))
            if (view->scene() && view->viewport()) result.append(view);
        return result;
    }
    static bool supported(QWidget *root) { return !surfaces(root).isEmpty(); }
    QJsonObject snapshot() const {
        QJsonObject saved;
        if(headerWidth!=0. || headerOffset!=0. || !pinned || headerScale!=0.)
            saved={{"timeline_header_width", headerWidth}, {"timeline_header_scroll", headerOffset},
                   {"timeline_header_pinned", pinned},{"timeline_header_scale",headerScale}};
        if(!sizes.isEmpty())saved["timeline_content_sizes"]=sizes;
        return saved;
    }
    void restoreState(const QJsonObject &saved) {
        sizes=saved["timeline_content_sizes"].toObject();
        headerWidth = qBound(0., saved["timeline_header_width"].toDouble(), 4096.);
        headerOffset = qBound(0., saved["timeline_header_scroll"].toDouble(), 4096.);
        pinned = saved["timeline_header_pinned"].toBool(true);
        const auto header=saved["timeline_header_scale"].toDouble();
        headerScale=qIsFinite(header) && header>=.7 && header<=3.?header:0.;
        configure();
    }
    bool apply(QWidget *surface, double factor) {
        if (!surface || !qIsFinite(factor) || factor < .7 || factor > 3.) return false;
        if (root != surface) {
            if (!restore()) return false;
            root = surface;
        }
        amount = factor;
        watch(surface);
        if (keyframeTrayUsesNativeView()) return releaseViews(true);
        const auto candidates = surfaces(surface);
        // A native Timeline scene can arrive after workspace restoration. Keep
        // its requested state and attach at the first ready viewport event.
        if (candidates.isEmpty()) return true;
        QScopedValueRollback<bool> guard(applying, true);
        for (auto view : candidates) {
            bool known = false;
            for (const auto &entry : entries)
                if (entry->position.content() == view) known = true;
            if (known) continue;
            QPointer<QWidget> focus = QApplication::focusWidget();
            if (focus && !panelContains(view, focus)) focus = nullptr;
            auto entry = std::make_unique<Entry>();
            const auto error = entry->position.acquire(view, surface, false, true);
            if (!error.isEmpty()) {
                logEvent("timeline.content.viewport.unavailable", {{"reason", error}});
                continue;
            }
            auto slot = entry->position.surface();
            auto layout = new QVBoxLayout(slot);
            layout->setContentsMargins(0, 0, 0, 0);
            entry->viewport = new TimelineContentViewport(view, slot);
            layout->addWidget(entry->viewport);
            auto presentation = entry->viewport;
            entry->controls=new TimelinePaneControls(presentation);
            auto *controls=entry->controls.data();
            controls->value=[this](const QString &key){return sizeFor(key);};
            controls->identityChanged=[this,presentation,controls]{
                if(presentation)configurePane(presentation,controls);
            };
            controls->set=[this,presentation,controls](const QString &key,double value){
                if(!presentation || key.isEmpty() || !qIsFinite(value) || value<.7 || value>3.)return;
                sizes[key]=value;
                configurePane(presentation,controls);
                if(changed)changed();
            };
            presentation->changed = [this, presentation] {
                if (!presentation || applying) return;
                headerWidth = presentation->retainedHeaderWidth();
                headerOffset = presentation->headerOffset();
                pinned = presentation->headerPinned();
                headerScale=presentation->headerScalePreference();
                configure(presentation);
                if (changed) changed();
            };
            presentation->show();
            slot->show();
            if (focus) focus->setFocus(Qt::OtherFocusReason);
            entries.push_back(std::move(entry));
        }
        configure();
        return !entries.empty();
    }
    bool restore() {
        pending.stop();
        clearWatch();
        const bool complete = releaseViews();
        if (complete) root = nullptr;
        return complete;
    }
protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::MouseButtonRelease) {
            auto button = qobject_cast<QAbstractButton *>(object);
            auto mouse = static_cast<QMouseEvent *>(event);
            if (button && trayButtons.contains(button) && button->isDown() && !button->isChecked() &&
                mouse->button() == Qt::LeftButton && button->rect().contains(mouse->pos()))
                prepareNativeTray();
        }
        if (!applying && root && (event->type() == QEvent::ChildAdded ||
            event->type() == QEvent::ChildPolished || event->type() == QEvent::Show)) pending.start(0);
        if (!applying && root && event->type() == QEvent::Paint) {
            auto widget=qobject_cast<QWidget *>(object);
            auto view=widget?qobject_cast<QGraphicsView *>(widget->parentWidget()):nullptr;
            if(view && view->objectName()=="m_TiTimelineView" && view->scene()) {
                bool known=false;
                for(const auto &entry:entries)if(entry->position.content()==view)known=true;
                if(!known && !keyframeTrayUsesNativeView()) pending.start(0);
            }
        }
        return false;
    }
private:
    struct Entry {
        NativePanelPosition position;
        QPointer<TimelineContentViewport> viewport;
        QPointer<TimelinePaneControls> controls;
    };
    bool releaseViews(bool retainSlotGeometry = false) {
        QScopedValueRollback<bool> guard(applying, true);
        bool complete = true;
        for (auto it = entries.begin(); it != entries.end();) {
            auto &entry = **it;
            auto view = entry.position.content();
            if (!entry.position.active() && !view) {
                it = entries.erase(it);
                continue;
            }
            if (!view || (entry.viewport && view->parentWidget() != entry.viewport) ||
                (!entry.viewport && view->parentWidget() != entry.position.contentParking())) {
                complete = false;
                ++it;
                continue;
            }
            QPointer<QWidget> focus = QApplication::focusWidget();
            if (focus && !panelContains(view, focus)) focus = nullptr;
            if (entry.viewport) {
                view->setParent(entry.position.contentParking());
                delete entry.viewport.data();
                delete entry.position.surface()->layout();
            }
            if (!entry.position.restore(retainSlotGeometry)) {
                complete = false;
                ++it;
                continue;
            }
            if (focus) focus->setFocus(Qt::OtherFocusReason);
            it = entries.erase(it);
        }
        return complete;
    }
    bool keyframeTrayUsesNativeView() const {
        for (auto button : trayButtons)
            if (button && (button->isChecked() || button->isDown())) return true;
        return false;
    }
    void clearWatch() {
        for (auto widget : watched) if (widget) widget->removeEventFilter(this);
        watched.clear();
        for (auto button : trayButtons) if (button) {
            button->removeEventFilter(this);
            disconnect(button, nullptr, this, nullptr);
        }
        resumePainting();
        trayButtons.clear();
    }
    void watchTrayButton(QAbstractButton *button) {
        if (!button || !button->isCheckable() || trayButtons.contains(button)) return;
        trayButtons.append(button);
        button->installEventFilter(this);
        connect(button, &QAbstractButton::toggled, this, [this](bool open) {
            if (open) prepareNativeTray();
            else pausePainting();
            pending.start(0);
        });
    }
    void prepareNativeTray() {
        // Hold presentation across the handoff, then let Resolve paint the
        // settled Timeline and its tray together.
        if (entries.empty()) return;
        pausePainting();
        releaseViews(true);
        pending.start(0);
    }
    void pausePainting() {
        if (!root || !root->updatesEnabled()) return;
        root->setUpdatesEnabled(false);
        pausedPainting = root;
    }
    void resumePainting() {
        if (pausedPainting) pausedPainting->setUpdatesEnabled(true);
        pausedPainting.clear();
    }
    double sizeFor(const QString &key) const {
        const double factor=sizes.value(key).toDouble(amount);
        return qIsFinite(factor) && factor>=.7 && factor<=3.?factor:amount;
    }
    void configurePane(TimelineContentViewport *viewport,TimelinePaneControls *controls) {
        viewport->configure(sizeFor(controls->key()),headerWidth,headerOffset,pinned,headerScale);
        controls->refresh();
    }
    void configure(TimelineContentViewport *origin=nullptr) {
        for (const auto &entry : entries)
            if (entry->viewport && entry->controls && entry->viewport!=origin)
                configurePane(entry->viewport,entry->controls);
    }
    void watch(QWidget *surface) {
        auto widgets = surface->findChildren<QWidget *>();
        widgets.prepend(surface);
        for (auto widget : widgets) {
            const auto name = widget->objectName();
            if (name == "btnShowKeyframeTray") watchTrayButton(qobject_cast<QAbstractButton *>(widget));
            const bool nativeViewport=widget->parentWidget() && widget->parentWidget()->objectName()=="m_TiTimelineView";
            if (widget != surface && name != "UiTiLayoutContainer" && name != "timelineViewsSplitter" &&
                name != "frameEditTimelinesContainer" && name != "m_TiTimelineView" &&
                name != "m_ToolbarBottom" && !nativeViewport) continue;
            if (!watched.contains(widget)) {
                watched.append(widget);
                widget->installEventFilter(this);
            }
        }
    }
    QPointer<QWidget> root, pausedPainting;
    QTimer pending;
    QList<QPointer<QWidget>> watched;
    QList<QPointer<QAbstractButton>> trayButtons;
    std::vector<std::unique_ptr<Entry>> entries;
    QJsonObject sizes;
    double amount = 1., headerWidth = 0., headerOffset = 0.,headerScale=0.;
    bool pinned = true, applying = false;
};
}
