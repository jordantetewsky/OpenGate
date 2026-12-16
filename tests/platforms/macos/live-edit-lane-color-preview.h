// Candidate integration for the native Edit Lane Color menu.
#include "../../../src/core/timelineeditlaneselection.h"
#include "../../../src/core/timelineeditlanepaint.h"
#include "../../../src/core/timelinelaneselectionbutton.h"
#include "../../../src/core/timelineindexlanerows.h"
#include <QScopedValueRollback>
#include "../../../src/platforms/macos/nativeedittrackidentity.h"
#include "../../../src/platforms/macos/nativefairlightlaneheaders.h"
#include "../../../src/platforms/macos/nativefairlightlanepaint.h"
#include "../../../src/platforms/macos/nativemixerlanetint.h"
#include "../../../src/platforms/macos/nativetimelinelanerecord.h"
#include "fairlight-paint-probe.h"
#include "fairlight-graphics-paint-probe.h"
#include "fairlight-color-context-probe.h"
#include "../../../src/platforms/macos/nativelanedocument.h"
#include "../../../src/platforms/macos/nativeeditlaneowner.h"
#include <QDynamicPropertyChangeEvent>
#include <QShortcut>
#include <QMouseEvent>
#include <QFrame>
namespace Unbound {
class DisposableEditLanePreview : public QObject {
public:
    explicit DisposableEditLanePreview(QObject *owner) : QObject(owner) {
        if (qEnvironmentVariableIntValue("OPENGATE_FAIRLIGHT_PAINT_PROBE") == 1) {
            new FairlightPaintProbe(this, disposableProject);
            if (qEnvironmentVariableIntValue("OPENGATE_FAIRLIGHT_NATIVE_LANE_PAINT") != 1)
                new FairlightGraphicsPaintProbe(this, disposableProject);
            new FairlightColorContextProbe(this, disposableProject);
        }
        if (qEnvironmentVariableIntValue("OPENGATE_FAIRLIGHT_NATIVE_LANE_PAINT") == 1) {
            fairlightPaint = new MacNativeFairlightLanePaint(this, laneProjectEnabled);
            mixerTint = new MacNativeMixerLaneTint(this, laneProjectEnabled);
        }
        for (auto widget : QApplication::topLevelWidgets()) {
            if (!dynamic_cast<PanelControls *>(widget)) continue;
            for (auto child : widget->findChildren<QObject *>())
                if (auto commands = dynamic_cast<ClipColorPreviewCommands *>(child)) {
                    menuCommands = commands;
                    fairlightHeaders = new MacNativeFairlightLaneHeaders(this,
                        [commands](QWidget &parent, const TimelineLaneCommands::Context &context) {
                            return commands->createLaneHeader(parent, context);
                        }, laneProjectEnabled, [this] { refreshEditLanes(); }, fairlightPresentation());
                    commands->setLaneContext([this](QWidget &origin, QPoint point) { return resolve(origin, point); });
                    qApp->installEventFilter(this);
                    return;
                }
        }
    }

protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease)
            observeBlankHeaderClick(object, *static_cast<QMouseEvent *>(event));
        if (event->type() == QEvent::Show) {
            if (auto widget = qobject_cast<QWidget *>(object)) {
                if (auto tree = TimelineIndexLaneRows::viewFor(*widget)) bindIndex(tree);
                if (auto view = qobject_cast<QGraphicsView *>(widget);
                    view && view->objectName() == "m_TiTimelineView") {
                    QTimer::singleShot(0, this, [this, view = QPointer<QGraphicsView>(view)] {
                        if (!view || !view->scene() || !laneProjectEnabled()) return;
                        enablePaint(*view);
                        if (const auto state = scenes.value(view->scene())) {
                            bindRefresh(*view, state);
                            state->reloadControls = true;
                            scheduleRefresh(state);
                        }
                    });
                }
            }
        }
        if (event->type() == QEvent::DynamicPropertyChange &&
            static_cast<QDynamicPropertyChangeEvent *>(event)->propertyName() == "openGateLaneBackgroundEvidence") {
            if (auto view = qobject_cast<QGraphicsView *>(object)) {
                const auto state = scenes.value(view->scene());
                if (laneProjectEnabled() && view->scene()) {
                    const auto active = state ? state : sceneState(*view);
                    bindRefresh(*view, active);
                    scheduleRefresh(active);
                }
            }
        }
        return false;
    }

private:
    struct SceneSession {
        TimelineEditLaneSelection selection;
        struct Header {
            QPointer<LaneColorMenu> controls;
            QPointer<QFrame> highlight;
            QPointer<TimelineLaneSelectionButton> selector;
            QStringList targets;
        };
        QPointer<QGraphicsView> view;
        std::optional<TimelineLaneCommands::Context> refresh;
        QHash<QString, Header> headers;
        bool refreshPending = false;
        bool reloadControls = false;
    };
    QHash<QGraphicsScene *, std::shared_ptr<SceneSession>> scenes;
    QPointer<ClipColorPreviewCommands> menuCommands;
    QPointer<MacNativeFairlightLaneHeaders> fairlightHeaders;
    QPointer<MacNativeFairlightLanePaint> fairlightPaint;
    QPointer<MacNativeMixerLaneTint> mixerTint;
    QPointer<QTreeView> index;
    QMetaObject::Connection indexSelection;
    bool syncingIndex = false;
    std::weak_ptr<SceneSession> blankPress;
    QPoint blankOrigin;

    static bool disposableProject() {
        const auto allowed = [](const QString &title) {
            return title == "OpenGate Disposable Lane Paint Stock Handoff Return" ||
                   title == "OpenGate Disposable UniqueTrackId Probe 20261213" ||
                   title == "OpenGate Disposable UniqueTrackId Reimport 20261213";
        };
        for (auto widget : QApplication::topLevelWidgets()) {
            if (widget->objectName() != "UiMainWindow") continue;
            for (auto title : widget->findChildren<QAbstractButton *>("btnProjectsMainBarProjectList"))
                if (allowed(title->text().trimmed())) return true;
            return allowed(widget->windowTitle().trimmed());
        }
        return false;
    }

    static bool laneProjectEnabled() {
#ifdef OPENGATE_LANE_COLOR_ALL_PROJECTS
        return MacNativeImageVerification::supportedImage().valid;
#else
        return disposableProject();
#endif
    }

    static QString key(QGraphicsObject *header) {
        const auto id = MacNativeEditTrackIdentity::inspect(header, true);
        return id.portableId.isEmpty() ? id.databaseId : id.portableId;
    }

    static QVector<TimelineEditLanePaint::LaneBounds> verifiedLanes(QGraphicsView &view) {
        const auto layout = TimelineTrackHeaderLayout::discover(&view);
        QVector<TimelineEditLanePaint::LaneBounds> result;
        const QColor nativeColor("#28282e");
        QHash<QGraphicsView *, QJsonArray> capturedSections;
        for (const auto &row : TimelineEditLaneRows::discover(view, layout.nativeHeaderRows)) {
            if (!row.header) continue;
            const auto evidence = TimelineEditLaneBackgroundProbe::evidence(view, *row.header);
            auto match = TimelineEditLanePaint::lastBackgroundFill(row.sceneBounds,
                evidence["opaque_fill_candidates"].toArray(), nativeColor);
            if (match.isEmpty() && row.body) {
                const auto body = row.body.data();
                if (!capturedSections.contains(body))
                    capturedSections.insert(body, TimelineEditLaneBackgroundProbe::sectionCandidates(view, *body));
                match = TimelineEditLanePaint::lastBackgroundFill(row.sceneBounds,
                    capturedSections.value(body), nativeColor);
            }
            if (match.isEmpty()) continue;
            const auto id = key(row.header);
            if (!id.isEmpty()) result.append({id, match, row.sceneBounds, nativeColor});
        }
        bool invertible = false;
        const auto sceneFromViewport = view.viewportTransform().inverted(&invertible);
        const QColor headerColor("#212126");
        if (invertible) {
            for (const auto &row : layout.nativeHeaderRows) {
                if (!row.header) continue;
                const auto id = key(row.header);
                if (id.isEmpty()) continue;
                const auto bounds = sceneFromViewport.mapRect(row.viewportBounds);
                const auto evidence = TimelineEditLaneBackgroundProbe::evidence(view, *row.header, true);
                const auto match = TimelineEditLanePaint::lastBackgroundFill(bounds,
                    evidence["opaque_fill_candidates"].toArray(), headerColor);
                if (!match.isEmpty()) result.append({id, match, bounds, headerColor, true});
                const auto gutter = TimelineEditLanePaint::headerGutterFill(bounds,
                    evidence["opaque_fill_candidates"].toArray(), headerColor);
                if (!gutter.isEmpty()) result.append({id, gutter, bounds, headerColor, true});
            }
        }
        return result;
    }

    std::shared_ptr<SceneSession> sceneState(QGraphicsView &view) {
        const auto scene = view.scene();
        auto state = scenes.value(scene);
        if (!state) {
            state = std::make_shared<SceneSession>();
            scenes.insert(scene, state);
            connect(scene, &QObject::destroyed, this, [this, scene] {
                const auto previous = scenes.take(scene);
                if (!previous) return;
                for (const auto &header : previous->headers) {
                    if (header.controls) { header.controls->hide(); header.controls->deleteLater(); }
                    if (header.highlight) { header.highlight->hide(); header.highlight->deleteLater(); }
                    if (header.selector) { header.selector->hide(); header.selector->deleteLater(); }
                }
            });
        }
        const auto rows = TimelineEditLaneRows::trackOrder(view);
        QStringList keys;
        for (const auto &row : rows) {
            const auto id = key(row.header);
            if (!id.isEmpty()) keys.append(id);
        }
        state->selection.sync(scene, std::move(keys));
        return state;
    }

    void scheduleRefresh(const std::shared_ptr<SceneSession> &state) {
        if (!state->refresh || state->refreshPending) return;
        state->refreshPending = true;
        QTimer::singleShot(0, this, [this, state] {
            state->refreshPending = false;
            if (!state->refresh) return;
            TimelineLaneCommands::refresh(*state->refresh);
            placeHeaders(state);
        });
    }

    void refreshEditLanes() {
        if (fairlightPaint) fairlightPaint->refresh(true);
        if (mixerTint) mixerTint->refresh();
        for (const auto &state : scenes) {
            state->reloadControls = true;
            if (state->view && state->view->isVisible()) scheduleRefresh(state);
        }
    }

    TimelineLaneCommands::Present fairlightPresentation() const {
        return [paint = fairlightPaint, mixer = mixerTint](const LaneColorMetadata::Assignments &assignments) {
            if (paint) paint->present(assignments);
            if (mixer) mixer->present(assignments);
        };
    }

    void bindRefresh(QGraphicsView &view, const std::shared_ptr<SceneSession> &state) {
        if (state->view == &view && state->refresh && state->refresh->timelineIsCurrent()) return;
        state->view = &view;
        state->refresh = makeContext(view, state, {});
    }

    static void enablePaint(QGraphicsView &view) {
        if (!view.property("openGateLaneProbeEnabled").toBool()) {
            view.setProperty("openGateLaneProbeEnabled", true);
            view.viewport()->update();
        }
        if (NativeTimelineClipPaint::usesOriginalViewport(&view) &&
            !view.viewport()->findChild<QWidget *>("openGateNativeClipPaint", Qt::FindDirectChildrenOnly))
            new NativeTimelineClipPaint(&view);
    }

    void placeHeaders(const std::shared_ptr<SceneSession> &state) {
        const auto view = state->view;
        const auto host = view ? dynamic_cast<TimelineContentViewport *>(view->parentWidget()) : nullptr;
        if (!view || !menuCommands || !state->refresh->timelineIsCurrent()) {
            for (const auto &header : state->headers) {
                if (header.controls) header.controls->hide();
                if (header.highlight) header.highlight->hide();
                if (header.selector) header.selector->hide();
            }
            return;
        }
        sceneState(*view);
        auto layout = TimelineTrackHeaderLayout::discover(view);
        auto surface = host ? host->presentation() : view->viewport();
        if (!host) layout.configure(surface->size(), 0., 0., true);
        QSet<QString> visible;
        for (const auto &row : layout.nativeHeaderRows) {
            if (!row.header) continue;
            const auto id = key(row.header);
            const auto selected = state->selection.context(id);
            if (selected.keys().isEmpty()) continue;
            visible.insert(id);
            auto &header = state->headers[id];
            const auto trackBounds = host ? host->laneTrackBounds(row.header)
                : TimelineLaneHeaderSpace::trackBounds(layout, row.header, 1.);
            const auto highlightBounds = trackBounds.adjusted(1, 1, -1, -1);
            if (header.highlight && header.highlight->parentWidget() != surface) {
                header.highlight->hide();
                header.highlight->deleteLater();
                header.highlight.clear();
            }
            if (state->selection.selected(id) && !highlightBounds.isEmpty()) {
                if (!header.highlight) {
                    header.highlight = new QFrame(surface);
                    header.highlight->setObjectName("openGateLaneSelection");
                    header.highlight->setAttribute(Qt::WA_TransparentForMouseEvents);
                    header.highlight->setFocusPolicy(Qt::NoFocus);
                    header.highlight->setStyleSheet(
                        "#openGateLaneSelection { background: rgba(0, 0, 0, 100); border: 1px solid #777b81; }");
                }
                header.highlight->setGeometry(highlightBounds);
                if (header.highlight->isHidden()) {
                    if (header.controls) header.highlight->stackUnder(header.controls);
                    else if (header.selector) header.highlight->stackUnder(header.selector);
                    header.highlight->show();
                }
            } else if (header.highlight) {
                header.highlight->hide();
            }
            const auto selector = host ? host->laneSelectionSpace(row.header)
                : TimelineLaneHeaderSpace::selectionSpace(layout, *view, row.header, 1.);
            placeSelector(header, *surface, selector, id, state);
            if (header.controls && (header.targets != selected.keys() ||
                                    header.controls->parentWidget() != surface)) {
                header.controls->hide();
                header.controls->deleteLater();
                header.controls.clear();
            }
            if (!header.controls) {
                header.targets = selected.keys();
                auto context = makeContext(*view, state, selected);
                context.headerTrack = id;
                header.controls = menuCommands->createLaneHeader(*surface, context);
            }
            if (!header.controls) continue;
            if (state->reloadControls) header.controls->reload();
            const auto minimum = header.controls->minimumSizeHint();
            const auto bounds = host ? host->laneControlsSpace(row.header, minimum)
                : TimelineLaneHeaderSpace::available(layout, row.header, 1., minimum);
            if (bounds.isEmpty()) {
                header.controls->hide();
                continue;
            }
            header.controls->setGeometry(QRect(bounds.topLeft(), QSize(bounds.width(), minimum.height())));
            if (header.controls->isHidden()) header.controls->show();
        }
        const auto ordered = state->selection.order();
        const QSet<QString> current(ordered.cbegin(), ordered.cend());
        for (auto header = state->headers.begin(); header != state->headers.end();) {
            if (visible.contains(header.key())) {
                ++header;
                continue;
            }
            if (header->controls) header->controls->hide();
            if (header->highlight) header->highlight->hide();
            if (header->selector) header->selector->hide();
            if (current.contains(header.key())) {
                if (state->reloadControls && header->controls) header->controls->reload();
                ++header;
                continue;
            }
            if (header->controls) header->controls->deleteLater();
            if (header->highlight) header->highlight->deleteLater();
            if (header->selector) header->selector->deleteLater();
            header = state->headers.erase(header);
        }
        state->reloadControls = false;
    }

    void observeBlankHeaderClick(QObject *receiver, const QMouseEvent &event) {
        if (event.button() != Qt::LeftButton) return;
        for (const auto &state : scenes) {
            if (!state->refresh || !state->selection.hasSelection()) continue;
            const auto view = state->view;
            const auto host = view ? dynamic_cast<TimelineContentViewport *>(view->parentWidget()) : nullptr;
            if (!view || receiver != (host ? host->presentation() : view->viewport())) continue;
            // Forwarded native events must not cancel the presented press.
            if (!state->refresh->timelineIsCurrent()) {
                blankPress.reset();
                return;
            }
            const auto pressed = blankPress.lock();
            blankPress.reset();
            QRect blank;
            if (host) {
                blank = host->blankLaneHeaderSpace();
            } else {
                auto layout = TimelineTrackHeaderLayout::discover(view);
                layout.configure(view->viewport()->size(), 0., 0., true);
                blank = TimelineLaneHeaderSpace::blankHeaderSpace(layout, 1.);
            }
            if (!blank.contains(event.pos())) return;
            if (event.type() == QEvent::MouseButtonPress) {
                blankPress = state;
                blankOrigin = event.globalPos();
                return;
            }
            if (pressed == state && (event.globalPos() - blankOrigin).manhattanLength()
                    < QApplication::startDragDistance())
                clearSelection(state);
            return;
        }
    }

    std::shared_ptr<SceneSession> indexTimeline() const {
        std::shared_ptr<SceneSession> found;
        for (const auto &state : scenes) {
            if (!state->refresh || !state->refresh->timelineIsCurrent()) continue;
            const auto view = state->view;
            const auto host = view ? dynamic_cast<TimelineContentViewport *>(view->parentWidget()) : nullptr;
            if (!view || !(host ? host->presentation()->isVisible() : view->isVisible())) continue;
            if (found) return {};
            found = state;
        }
        return found;
    }

    static QMap<QString, QString> timelineNumbers(const SceneSession &state) {
        if (!state.view) return {};
        const auto rows = TimelineEditLaneRows::trackOrder(*state.view);
        QMap<QString, QString> result;
        for (const QString &prefix : {QString("A"), QString("V")}) {
            const QString section = prefix == "A" ? "AudioTrackControlsView" : "VideoTrackControlsView";
            QVector<QGraphicsObject *> group;
            for (const auto &row : rows)
                if (row.header && row.section && row.section->widget() &&
                    row.section->widget()->objectName() == section) group.append(row.header);
            if (prefix == "V") std::reverse(group.begin(), group.end());
            QMap<QString, QString> verified;
            QSet<QString> seen;
            for (int i = 0; i < group.size(); ++i) {
                const auto number = prefix + QString::number(i + 1);
                const auto identity = key(group.at(i));
                const auto rendered = MacNativeEditTrackIdentity::displayedNumber(group.at(i), prefix);
                if (identity.isEmpty() || seen.contains(identity) ||
                    (!rendered.isEmpty() && rendered != number)) {
                    verified.clear();
                    break;
                }
                seen.insert(identity);
                verified.insert(number, identity);
            }
            for (auto it = verified.cbegin(); it != verified.cend(); ++it)
                result.insert(it.key(), it.value());
        }
        return result;
    }

    static TimelineIndexLaneRows indexRows(QTreeView &tree, const SceneSession &state) {
        return {tree, state.selection.order(), timelineNumbers(state)};
    }

    void bindIndex(QTreeView *tree) {
        if (index == tree || !tree->selectionModel()) return;
        disconnect(indexSelection);
        index = tree;
        indexSelection = connect(tree->selectionModel(), &QItemSelectionModel::selectionChanged,
                                 this, [this] {
            if (syncingIndex || !index) return;
            const auto state = indexTimeline();
            if (!state) return;
            const auto rows = indexRows(*index, *state);
            const auto keys = rows.selection(*index->selectionModel());
            if (!keys) return;
            const auto current = rows.keyFor(index->currentIndex());
            state->selection.replace(*keys, current);
            placeHeaders(state);
        });
        if (const auto state = indexTimeline()) {
            const auto rows = indexRows(*tree, *state);
            const auto selected = rows.selection(*tree->selectionModel());
            if (selected && !selected->isEmpty()) {
                state->selection.replace(*selected, rows.keyFor(tree->currentIndex()));
                scheduleRefresh(state);
            } else {
                refreshIndex(state);
            }
        }
    }

    void refreshIndex(const std::shared_ptr<SceneSession> &state) {
        if (!index || !index->isVisible() || indexTimeline() != state) return;
        const auto rows = indexRows(*index, *state);
        const QScopedValueRollback<bool> guard(syncingIndex, true);
        rows.showSelection(*index->selectionModel(), state->selection.keys());
    }

    std::optional<TimelineLaneCommands::Context> resolveIndex(QTreeView &tree, QPoint point) {
        const auto state = indexTimeline();
        if (!state) return {};
        bindIndex(&tree);
        const auto rows = indexRows(tree, *state);
        const auto key = rows.keyFor(tree.indexAt(tree.viewport()->mapFromGlobal(point)));
        logEvent("lane-color.index.context", {{"matched_tracks", rows.matchedTracks()},
            {"timeline_tracks", state->selection.order().size()}, {"resolved", !key.isEmpty()},
            {"index_numbers", QJsonArray::fromStringList(rows.numbers())},
            {"timeline_numbers", QJsonArray::fromStringList(timelineNumbers(*state).keys())}});
        if (key.isEmpty()) return {};
        const auto keys = rows.selection(*tree.selectionModel());
        if (!keys) return {};
        state->selection.replace(*keys, rows.keyFor(tree.currentIndex()));
        scheduleRefresh(state);
        if (!state->view) return {};
        auto context = makeContext(*state->view, state, state->selection.context(key));
        const auto current = context.timelineIsCurrent;
        const auto expected = timelineNumbers(*state);
        const std::weak_ptr<SceneSession> weak = state;
        context.timelineIsCurrent = [current, expected, weak] {
            const auto active = weak.lock();
            return current() && active && timelineNumbers(*active) == expected;
        };
        return context;
    }

    void placeSelector(SceneSession::Header &header, QWidget &surface, const QRect &bounds,
                       const QString &key, const std::shared_ptr<SceneSession> &state) {
        if (header.selector && header.selector->parentWidget() != &surface) {
            header.selector->hide();
            header.selector->deleteLater();
            header.selector.clear();
        }
        if (bounds.isEmpty()) {
            if (header.selector) header.selector->hide();
            return;
        }
        if (!header.selector) {
            header.selector = new TimelineLaneSelectionButton(&surface);
            const std::weak_ptr<SceneSession> weak = state;
            connect(header.selector, &QAbstractButton::clicked, this,
                    [this, weak, key, button = header.selector] {
                const auto active = weak.lock();
                if (!button || !active || !active->refresh || !active->refresh->timelineIsCurrent()) return;
                const auto before = active->selection.keys().size();
                active->selection.press(key, button->selectionModifiers());
                logEvent("lane-color.selection.press", {{"before", before},
                    {"after", active->selection.keys().size()},
                    {"modifiers", int(button->selectionModifiers())}});
                refreshIndex(active);
                placeHeaders(active);
            });
            auto clear = new QShortcut(QKeySequence(Qt::Key_Escape), header.selector);
            clear->setContext(Qt::WidgetShortcut);
            connect(clear, &QShortcut::activated, this, [this, weak] { clearSelection(weak); });
        }
        header.selector->setGeometry(bounds);
        header.selector->setChecked(state->selection.selected(key));
        if (header.selector->isHidden()) header.selector->show();
    }

    void clearSelection(const std::weak_ptr<SceneSession> &weak) {
        const auto state = weak.lock();
        if (!state || !state->refresh || !state->refresh->timelineIsCurrent()) return;
        state->selection.clear();
        refreshIndex(state);
        placeHeaders(state);
    }

    std::optional<TimelineLaneCommands::Context> resolve(QWidget &origin, QPoint point) {
        if (!laneProjectEnabled()) return {};
        if (MacNativeFairlightTrackSelection::controlView(origin))
            return MacNativeFairlightLaneContext::resolve(origin, point,
                [headers = fairlightHeaders] {
                    if (headers) headers->documentChanged();
                }, fairlightPresentation());
        if (const auto tree = TimelineIndexLaneRows::viewFor(origin)) return resolveIndex(*tree, point);
        const auto target = TimelineEditLaneRows::hit(origin, point);
        if (!target || !target->view || !target->lane.header || !target->view->scene()) {
            logEvent("lane-color.visual-probe.context", {{"resolved", false}});
            return {};
        }
        const QPointer<QGraphicsView> view = target->view;
        enablePaint(*view);
        const auto row = key(target->lane.header);
        QJsonArray identities;
        for (const auto &track : TimelineEditLaneRows::trackOrder(*view)) {
            if (identities.size() >= 32) break;
            if (!track.header) continue;
            const auto identity = MacNativeEditTrackIdentity::inspect(track.header, true);
            QString ownerStatus;
            const auto owner = MacNativeEditLaneOwner::inspect(identity.model, ownerStatus);
            const auto manifestHash = owner && owner->manifest ? QString::fromLatin1(
                QCryptographicHash::hash(*owner->manifest, QCryptographicHash::Sha256).toHex()) : QString{};
            identities.append(QJsonObject{{"database_id", identity.databaseId},
                                          {"portable_id", identity.portableId},
                                          {"timeline_owner_status", ownerStatus},
                                          {"sequence_id", owner ? owner->sequenceId : QString{}},
                                          {"media_pool_item_id", owner ? owner->mediaPoolItemId : QString{}},
                                          {"manifest_sha256", manifestHash}});
        }
        logEvent("lane-color.track-identities", {{"clicked", row}, {"tracks", identities}});
        const auto state = sceneState(*view);
        auto selection = state->selection.context(row);
        if (selection.keys().isEmpty()) return {};
        bindRefresh(*view, state);
        scheduleRefresh(state);
        auto context = makeContext(*view, state, std::move(selection));
        if (!context.timelineIsCurrent()) return {};
        return context;
    }

    static bool preparePortableIds(QGraphicsView &view, const QByteArray &expected,
                                   const QByteArray &updated) {
        const auto previous = QJsonDocument::fromJson(expected).object()["tracks"].toObject();
        const auto next = QJsonDocument::fromJson(updated).object()["tracks"].toObject();
        QSet<QString> needed;
        for (auto it = next.begin(); it != next.end(); ++it)
            if (previous[it.key()] != it.value()) needed.insert(it.key());
        if (needed.isEmpty()) return true;
        for (const auto &row : TimelineEditLaneRows::trackOrder(view)) {
            const auto id = key(row.header);
            if (!needed.contains(id)) continue;
            if (!MacNativeEditTrackIdentity::initializePortableId(row.header, id)) return false;
            needed.remove(id);
        }
        return needed.isEmpty();
    }

    TimelineLaneCommands::Context makeContext(QGraphicsView &root,
            const std::shared_ptr<SceneSession> &state, LaneTrackSelection selection) {
        const QPointer<QGraphicsView> view = &root;
        const QPointer<QGraphicsScene> scene = root.scene();
        TimelineNativeTrackRows::Row ownerRow;
        QPointer<QObject> ownerTrack;
        QString timelineId;
        for (const auto &row : TimelineEditLaneRows::trackOrder(root)) {
            const auto track = MacNativeEditTrackIdentity::inspect(row.header, true).model;
            QString status;
            const auto owner = MacNativeEditLaneOwner::inspect(track, status);
            if (!owner || !owner->manifest) continue;
            ownerRow = row;
            ownerTrack = track;
            timelineId = owner->mediaPoolItemId;
            break;
        }
        const auto currentScene = [scene, view, ownerRow, ownerTrack] {
            return view && scene && view->scene() == scene && ownerTrack &&
                TimelineEditLaneRows::controlsFor(scene, ownerRow) && laneProjectEnabled();
        };
        const std::weak_ptr<SceneSession> weak = state;
        LaneColorMetadata metadata(
            [ownerTrack, timelineId, currentScene]() -> std::optional<QByteArray> {
                if (!currentScene()) return {};
                QString status;
                const auto owner = MacNativeEditLaneOwner::inspect(ownerTrack, status);
                return owner && owner->mediaPoolItemId == timelineId
                    ? owner->manifest : std::nullopt;
            },
            [owner = QPointer<DisposableEditLanePreview>(this), weak, ownerTrack, timelineId, currentScene, view](
                    const QByteArray &expected, const QByteArray &updated) {
                if (!currentScene() || !preparePortableIds(*view, expected, updated) || !currentScene())
                    return false;
                return MacNativeLaneHistory::submit(expected, updated,
                    [owner, weak, ownerTrack, timelineId](const QByteArray &previous, const QByteArray &next) {
                        if (!owner || !laneProjectEnabled()) return false;
                        QString status;
                        MacNativeEditLaneOwner::Change change{timelineId, previous, next};
                        MacNativeEditLaneOwner::inspect(ownerTrack, status, &change);
                        if (change.applied) {
                            if (owner->fairlightHeaders) owner->fairlightHeaders->documentChanged();
                            if (const auto active = weak.lock()) {
                                active->reloadControls = true;
                                owner->scheduleRefresh(active);
                            }
                        }
                        logEvent("lane-color.timeline-write", {{"applied", change.applied},
                                                               {"owner_status", status}});
                        return change.applied;
                    },
                    [&ownerTrack, &timelineId, &expected, &updated](void *stack) {
                        QString status;
                        MacNativeEditLaneOwner::Change request{timelineId, expected, updated};
                        const auto owner = MacNativeEditLaneOwner::inspect(ownerTrack, status, &request, stack);
                        return owner && owner->mediaPoolItemId == timelineId &&
                            owner->manifest && *owner->manifest == expected &&
                            status != "media-pool-metadata-uninitialized";
                    });
            });
        const auto visible = [view, currentScene] {
            return currentScene() ? verifiedLanes(*view) : QVector<TimelineEditLanePaint::LaneBounds>{};
        };
        const auto paint = TimelineEditLanePaint::bind(root, visible);
        TimelineLaneCommands::Context context{
            std::move(selection), std::move(metadata), currentScene,
            [paint, mixer = mixerTint](const LaneColorMetadata::Assignments &assignments) {
                paint(assignments);
                if (mixer) mixer->present(assignments);
            }};
        if (state->selection.hasSelection())
            context.clearSelection = [owner = QPointer<DisposableEditLanePreview>(this), weak] {
                if (owner) owner->clearSelection(weak);
            };
        return context;
    }
};

inline void installNativeColorProbeService(QObject *owner, const QString &) {
    new DisposableEditLanePreview(owner);
}
} // namespace Unbound
