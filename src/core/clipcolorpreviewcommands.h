// SPDX-License-Identifier: MIT
#pragma once
#include "clipcolorpresetcommands.h"
#include "trackcolorpresetmenu.h"
#include "clipcolorselector.h"
#include "clipcolornativecommands.h"
#include "isolatednativeaction.h"
#include "mediapoolclipcolorpreview.h"
#include "menuactioncolorswatch.h"
#include "menutrackingcommand.h"
#include "nativeclipcoloractions.h"
#include "nativeclipcolormenus.h"
#include "nativetimelineclippaint.h"
#include "panelcommands.h"
#include "timelineclipcolorpreview.h"
#include "timelinelanecommands.h"
#include <QScopedValueRollback>
namespace Unbound {
// Wire the existing command registry and native menus to surface adapters.
// This coordinator implements no painting, scene mutation or delegate lifecycle.
class ClipColorPreviewCommands : public QObject {
  public:
    ClipColorPreviewCommands(QObject *owner, PanelCommands *commands,
                             std::function<void()> manager = {}, bool preview = true,
                             ColorPalette *palette = nullptr,
                             ClipColorAssignmentBackend *document = nullptr,
                             TimelineLaneCommands::ResolveContext laneContext = {})
        : QObject(owner), commands(commands), pool(this), openManager(std::move(manager)),
          previewEnabled(preview), sharedPalette(palette), document(document) {
        QPointer<ClipColorPreviewCommands> alive = this;
        if (previewEnabled)
            for (const auto &surface : surfaces())
                for (const QString &operation : {QString("red"), QString("clear")}) {
                    const auto id = "clip-color." + surface.key + "." + operation;
                    commands->add({id,
                                   surface.label + " Clip Color / " +
                                       (operation == "red" ? "Preview Red (Temporary)"
                                                           : "Clear Temporary Preview"),
                                   [alive, operation] {
                                       return alive && alive->available(alive->focus(), operation);
                                   },
                                   [alive, operation] {
                                       if (alive)
                                           alive->apply(alive->focus(), operation);
                                   },
                                   surface.panel});
                }
        if (palette)
            presets = new ClipColorPresetCommands(
                this, commands, *palette, [this](QWidget *origin) { return timeline(origin); });
        if (palette) {
            selector = new ClipColorSelector(this, *palette);
            commands->add({"clip-color.selector", "Clip Color Selector",
                [alive] { return alive && alive->selectorAvailable(); },
                [alive] { if (alive) alive->openSelector(); },
                "*", [alive](int key) {
                    return alive && ClipColorSelector::invokeHeld(key,[alive] {
                        return alive && alive->commands->invoke("clip-color.selector","resolve-preset-input");
                    });
                }});
            new NativeTimelineClipPaintDiscovery(this);
        }
        nativeAssignments = new ClipColorNativeCommands(this,
            [this](QWidget *origin) { return timeline(origin); });
        nativeColors = new NativeClipColorActions(
            this, [this](QAction *action) { nativeColorTriggered(action); });
        nativeMenus = new NativeClipColorMenus(this,
            [this](QMenu *menu, QWidget *origin) { prepare(menu, origin); },
            [this](QMenu *menu, QWidget *origin) { prepareTrack(menu, origin); });
        setLaneContext(std::move(laneContext));
    }
    void setLaneContext(TimelineLaneCommands::ResolveContext resolve) {
        if (!sharedPalette || !resolve) {
            nativeMenus->setTrackContext({});
            return;
        }
        QPointer<ClipColorPreviewCommands> alive = this;
        nativeMenus->setTrackContext([alive, resolve = std::move(resolve)](
                                         QMenu &menu, QAction *trackColor, QWidget &origin, QPoint point) {
            if (!alive) return false;
            auto context = resolve(origin, point);
            if (!alive || !context) return false;
            return TimelineLaneCommands::prepare(menu, trackColor, *alive->sharedPalette,
                                          std::move(*context), alive->openLaneManager());
        });
    }
    LaneColorMenu *createLaneHeader(QWidget &parent, const TimelineLaneCommands::Context &context) {
        return sharedPalette ?
            TimelineLaneCommands::headerControls(parent, *sharedPalette, context, openLaneManager()) : nullptr;
    }
    ClipColorSelector *colorSelector() const {return selector;}
    bool openDeviceSelector(QGraphicsView *activeTimeline) {
        if(!selector || ClipColorSelector::inputActive() || !PanelCommandContext::blocked().isEmpty())return false;
        auto *origin=focus();
        if(!target(origin).surface)origin=activeTimeline;
        return openSelector(origin);
    }
    ~ClipColorPreviewCommands() override {
        delete selector;
        for (const auto &entry : menus)
            for (auto action : {entry.separator, entry.red, entry.manager})
                if (action)
                    delete action;
        for (auto adapter : timelines)
            if (adapter)
                delete adapter;
    }

  private:
    struct Surface {
        QString key, label, panel;
    };
    struct Menu {
        QPointer<QWidget> origin;
        QPointer<QAction> separator, red, manager;
    };
    QPointer<PanelCommands> commands;
    MediaPoolClipColorPreview pool;
    QPointer<QWidget> explicitFocus;
    std::function<void()> openManager;
    bool previewEnabled = true;
    ColorPalette *sharedPalette = nullptr;
    QPointer<ClipColorAssignmentBackend> document;
    ClipColorPresetCommands *presets = nullptr;
    TrackColorPresetMenu trackColors{this};
    ClipColorSelector *selector = nullptr;
    NativeClipColorActions *nativeColors = nullptr;
    NativeClipColorMenus *nativeMenus = nullptr;
    ClipColorNativeCommands *nativeAssignments = nullptr;
    QHash<QGraphicsView *, QPointer<TimelineClipColorPreview>> timelines;
    QHash<QMenu *, Menu> menus;
    std::function<void()> openLaneManager() {
        if (!openManager) return {};
        QPointer<ClipColorPreviewCommands> alive = this;
        return [alive] {
            if (alive) MenuTrackingCommand::queue(alive, alive->openManager);
        };
    }
    static QList<Surface> surfaces() {
        QList<Surface> result{{"timeline", "Timeline", "frameConformTimelines"}};
        if (qEnvironmentVariableIntValue("OPENGATE_EXPERIMENTAL_MEDIA_POOL_COLORS") == 1)
            result.append({"media-pool", "Media Pool", "frameEditPageMediaPool"});
        return result;
    }
    static PanelCommandContext::Target target(QWidget *widget) {
        return PanelCommandContext::capture(widget, PanelCommandContext::clipColorPanels());
    }
    QWidget *focus() const {
        return explicitFocus ? explicitFocus.data() : QApplication::focusWidget();
    }
    std::optional<ClipColorAssignmentBackend::Selection> selectorDocument(QWidget *origin) const {
        if (!origin || textEditor(origin)) return {};
        const auto panel = target(origin).panel;
        const bool pool = panel == "frameEditPageMediaPool" || panel == "frameAudioPanelMediaPoolContainer";
        if (!pool && panel != "FL Timeline") return {};
        auto *backend=document ? document.data() : platformClipColorAssignmentBackend();
        if (!backend || !backend->isActive()) return {};
        auto selection=backend->documentSelection(origin);
        if (!selection || !selection->surface || !selection->valid || !selection->apply ||
            selection->records.isEmpty() || !selection->valid()) return {};
        if (pool) selection->sourceDefault = true;
        else if (!selection->preview) return {};
        return selection;
    }
    bool selectorAvailable() {
        return ClipColorSelector::canOpen(timeline(focus())) || selectorDocument(focus()).has_value();
    }
    void openSelector() {openSelector(focus());}
    bool openSelector(QWidget *origin) {
        if(!origin || !selector)return false;
        if (auto *adapter=timeline(origin))return selector->open(adapter);
        if (auto selection=selectorDocument(origin))return selector->openDocument(std::move(*selection));
        return false;
    }
    TimelineClipColorPreview *timeline(QWidget *widget) {
        const auto panel = target(widget);
        if (panel.panel != "frameConformTimelines")
            return nullptr;
        QGraphicsView *view = nullptr;
        for (auto p = widget; p; p = panelParent(p))
            if (p->objectName() == "m_TiTimelineView")
                view = qobject_cast<QGraphicsView *>(p);
        if (!view)
            for (auto candidate : QApplication::allWidgets())
                if (candidate->objectName() == "m_TiTimelineView" && candidate->isVisible() &&
                    panelContains(panel.surface, candidate)) {
                    auto found = qobject_cast<QGraphicsView *>(candidate);
                    if (!found)
                        continue;
                    if (view)
                        return nullptr;
                    view = found;
                }
        if (!view)
            return nullptr;
        if (!timelines.value(view)) {
            timelines[view] = TimelineClipColorPreview::ensure(view, sharedPalette, document);
            connect(view, &QObject::destroyed, this, [this, view] { timelines.remove(view); });
        }
        return timelines.value(view);
    }
    bool available(QWidget *widget, const QString &operation) {
        if (!widget || textEditor(widget))
            return false;
        const auto panel = target(widget);
        if (!panel.surface)
            return false;
        if (panel.panel == "frameConformTimelines") {
            auto adapter = timeline(widget);
            return adapter && (operation == "clear" || adapter->hasSelection());
        }
        return qEnvironmentVariableIntValue("OPENGATE_EXPERIMENTAL_MEDIA_POOL_COLORS") == 1 &&
               panel.panel == "frameEditPageMediaPool" &&
               (operation == "clear" || pool.hasSelection(panel.surface));
    }
    void apply(QWidget *widget, const QString &operation) {
        if (!available(widget, operation))
            return;
        const auto panel = target(widget);
        if (panel.panel == "frameConformTimelines") {
            auto adapter = timeline(widget);
            if (operation == "clear")
                adapter->clear();
            else
                adapter->applySelected(Qt::red);
        } else if (operation == "clear")
            pool.clear(panel.surface);
        else
            pool.applySelected(panel.surface, Qt::red);
    }
    QString id(QWidget *origin, const QString &operation) const {
        const auto panel = target(origin);
        for (const auto &surface : surfaces())
            if (surface.panel == panel.panel)
                return "clip-color." + surface.key + "." + operation;
        return {};
    }
    void queue(QMenu *menu, const QString &operation) {
        const auto origin = menus.value(menu).origin;
        const auto command = id(origin, operation);
        MenuTrackingCommand::queue(this, [this, origin, command] {
            if (!origin || command.isEmpty() || !commands)
                return;
            QScopedValueRollback<QPointer<QWidget>> guard(explicitFocus, origin);
            commands->invoke(command, "opengate-command-menu");
        });
    }
    void nativeColorTriggered(QAction *action) {
        QWidget *origin = focus();
        if (qobject_cast<QMenu *>(origin) || QApplication::activePopupWidget())
            for (auto it = menus.cbegin(); it != menus.cend(); ++it)
                if (it.key()->isVisible() && it.key()->actions().contains(action)) {
                    origin = it.value().origin;
                    break;
                }
        if (!origin || textEditor(origin))
            return;
        const auto panel = target(origin);
        if (panel.panel == "frameConformTimelines") {
            if (auto adapter = timeline(origin))
                adapter->clearSelected();
        } else if (panel.panel == "frameEditPageMediaPool" || panel.panel == "frameAudioPanelMediaPoolContainer") {
            pool.clearSelected(panel.surface);
            auto *backend = document ? document.data() : platformClipColorAssignmentBackend();
            if (!backend || !backend->isActive()) return;
            const auto selected = backend->documentSelection(origin);
            if (selected && selected->apply && selected->valid && selected->valid() &&
                std::any_of(selected->records.cbegin(), selected->records.cend(),
                            [](const auto &value) { return value.present; }))
                selected->apply({}, {}, "Clear Media Pool Paint");
        }
    }
    void prepare(QMenu *menu, QWidget *origin) {
        const auto panel = target(origin).panel;
        std::optional<ClipColorAssignmentBackend::Selection> nativeSelection;
        const bool poolMenu = panel == "frameEditPageMediaPool" || panel == "frameAudioPanelMediaPoolContainer";
        if (presets && origin && !textEditor(origin) &&
            (poolMenu || PanelCommandContext::capture(origin, {"WStackPage_Audio", "FL Timeline"}).surface)) {
            const auto backend = document ? document.data() : platformClipColorAssignmentBackend();
            if (backend && backend->isActive()) nativeSelection = backend->documentSelection(origin);
        }
        const auto pageSelection = nativeSelection ? &*nativeSelection : nullptr;
        if (nativeAssignments)
            nativeAssignments->prepare(menu, origin, panel == "frameConformTimelines" ? timeline(origin) : nullptr,
                poolMenu ? nullptr : pageSelection,
                pageSelection && !ClipColorPresetCommands::selectedDocumentPreset(*pageSelection).isEmpty());
        if (presets)
            presets->prepare(menu, origin, pageSelection);
        const bool managerSupported =
            openManager && (panel == "frameConformTimelines" || poolMenu || pageSelection);
        const bool presetSupported = presets && (panel == "frameConformTimelines" || pageSelection);
        const bool redSupported =
            previewEnabled && !id(origin, "red").isEmpty() && !presetSupported;
        const bool supported = managerSupported || redSupported || presetSupported;
        if (!supported) {
            if (menus.contains(menu)) {
                auto &entry = menus[menu];
                entry.origin = nullptr;
                for (auto action : {entry.separator, entry.red, entry.manager})
                    if (action)
                        action->setVisible(false);
            }
            return;
        }
        auto &entry = ensureMenu(menu);
        nativeColors->watch(menu);
        prepareManagerAction(menu, entry, managerSupported);
        if (!redSupported) {
            for (auto action : {entry.separator, entry.red})
                if (action)
                    action->setVisible(false);
            entry.origin = origin;
            return;
        }
        if (!entry.red || !menu->actions().contains(entry.red)) {
            for (auto action : {entry.separator, entry.red})
                if (action)
                    delete action;
            entry.separator = menu->addSeparator();
            entry.red =
                IsolatedNativeAction::create("Red", this, [this, menu] { queue(menu, "red"); });
            entry.red->setToolTip("Temporary color preview; clears when Resolve closes");
            entry.red->setObjectName("openGateRedClipPreview");
            menu->addAction(entry.red);
            new MenuActionColorSwatch(menu, entry.red, Qt::red);
        }
        entry.origin = origin;
        for (auto action : {entry.separator, entry.red})
            if (action)
                action->setVisible(true);
        entry.red->setProperty("openGateCommandId", id(origin, "red"));
        entry.red->setEnabled(available(origin, "red"));
        logEvent("clip-color.menu.prepared", {{"panel", target(origin).panel},
                                              {"red_enabled", entry.red->isEnabled()},
                                              {"native_name", menu->objectName()},
                                              {"temporary", true}});
    }
    Menu &ensureMenu(QMenu *menu) {
        if (!menus.contains(menu)) {
            connect(menu, &QObject::destroyed, this, [this, menu] {
                const auto entry = menus.take(menu);
                for (auto action : {entry.separator, entry.red, entry.manager})
                    if (action)
                        delete action;
            });
            menus.insert(menu, {});
        }
        return menus[menu];
    }
    void prepareTrack(QMenu *menu, QWidget *origin) {
        if (nativeAssignments) nativeAssignments->prepare(menu, nullptr, nullptr);
        if (presets) presets->prepare(menu, nullptr);
        const auto trackSurface = PanelCommandContext::capture(
            origin, {"frameConformTimelines", "frameTimelineTrackControl", "frameTimelineTracksView", "FL Timeline"});
        const bool supported = trackSurface.surface &&
            (trackSurface.panel == "frameConformTimelines" ||
             PanelCommandContext::capture(origin, {"WStackPage_Audio"}).surface);
        trackColors.prepare(menu, supported ? origin : nullptr, sharedPalette);
        if ((!supported || !openManager) && !menus.contains(menu))
            return;
        auto &entry = ensureMenu(menu);
        entry.origin = nullptr;
        for (auto action : {entry.separator, entry.red})
            if (action)
                action->setVisible(false);
        prepareManagerAction(menu, entry, supported && openManager);
    }
    void prepareManagerAction(QMenu *menu, Menu &entry, bool managerSupported) {
        if (managerSupported) {
            if (!entry.manager) {
                entry.manager = IsolatedNativeAction::create("Color Manager…", this, [this] {
                    MenuTrackingCommand::queue(this, [this] {
                        if (openManager)
                            openManager();
                    });
                });
                entry.manager->setObjectName("openGateClipColorManager");
                entry.manager->setProperty("openGateCommandId", "color-manager.open");
            }
            if (!menu->actions().contains(entry.manager))
                menu->insertAction(menu->actions().isEmpty() ? nullptr : menu->actions().front(),
                                   entry.manager);
        }
        if (entry.manager)
            entry.manager->setVisible(managerSupported);
    }
};
} // namespace Unbound
