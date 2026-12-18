// SPDX-License-Identifier: MIT
#include "../../../src/core/lanecolormenu.h"
#include "../../../src/core/clipfillpaintdevice.h"
#include "../../../src/core/clipcolorpreviewcommands.h"
#include "../../../src/core/lanebackgroundreplay.h"
#include "../../../src/core/nativeclipcolormenus.h"
#include "../../../src/core/nativetimelineclippaint.h"
#include "../../../src/core/timelinecontentviewport.h"
#include "../../../src/core/timelineeditlanepaint.h"
#include "../../../src/core/timelineeditlanebackgroundprobe.h"
#include "../../../src/core/timelineeditlanerows.h"
#include "../../../src/core/timelineeditlaneselection.h"
#include "../../../src/core/timelineindexlanerows.h"
#include "../../../src/core/timelinelaneselectionbutton.h"
#include "../../core/colors/lanehandoffchecks.h"
#include <QStandardItemModel>
#include <QApplication>
#include <QComboBox>
#include <QGraphicsWidget>
#include <QTemporaryDir>
#include <cstdio>

static QAction *laneChoice(const QMenu &menu, const QString &id) {
    for (auto action : menu.actions())
        if (action->property("openGateLaneSwatchId") == id) return action;
    return nullptr;
}

static bool reopenedPillUsesCurrentPalette(Unbound::ColorPalette &palette) {
    QWidget header;
    Unbound::LaneTrackSelection selection;
    selection.setTrackOrder({"A1"});
    selection.click("A1");
    Unbound::LaneColorMetadata metadata([] { return std::optional<QByteArray>{QByteArray{}}; }, {});
    const auto controls = Unbound::LaneColorMenu::createControls(header, palette, selection, metadata);
    if (!controls) return false;
    const auto pill = controls->findChild<QAbstractButton *>("openGateLaneColorPill");
    if (!pill) return false;
    auto renamed = palette.state();
    renamed.categories.first().name = "Renamed Category";
    renamed.presets.first().name = "Renamed Swatch";
    const auto id = renamed.presets.first().id;
    for (int index = 0; index < 100; ++index) {
        auto preset = renamed.presets.first();
        preset.id = QString("scroll-fixture-%1").arg(index);
        preset.name = QString("Scroll fixture %1").arg(index);
        renamed.presets.append(preset);
    }
    if (!palette.replace(renamed).isEmpty()) return false;
    pill->click();
    const auto picker = pill->findChild<QMenu *>("openGateLanePillMenu", Qt::FindDirectChildrenOnly);
    const auto check = [&](QMenu *menu) {
        if (!menu) return false;
        const auto actions = menu->actions();
        const auto stock = laneChoice(*menu, "resolve-stock-blue");
        const auto swatch = laneChoice(*menu, id);
        QAction *category = nullptr;
        for (auto action : actions) {
            if (action->menu()) return false;
            if (action->isSeparator() && action->text() == "Renamed Category") category = action;
        }
        const bool updated = stock && swatch && swatch->text() == "Renamed Swatch" && category &&
            actions.indexOf(stock) < actions.indexOf(category) &&
            actions.indexOf(category) < actions.indexOf(swatch);
        Unbound::MenuOverflowScroll::refresh(menu);
        for (int pass = 0; pass < 8; ++pass) QApplication::processEvents();
        const auto scroll = menu->findChild<QScrollBar *>("openGateMenuOverflowScroll");
        const bool scrollable = scroll && scroll->isVisible() && scroll->maximum() > 0;
        if (scrollable) scroll->setValue(scroll->maximum());
        for (int pass = 0; pass < 8; ++pass) QApplication::processEvents();
        const auto last = laneChoice(*menu, "scroll-fixture-99");
        const bool swatchReachable = last && menu->rect().contains(menu->actionGeometry(last));
        if (!updated || !scrollable || !swatchReachable)
            std::fprintf(stderr, "Lane picker updated=%d scrollable=%d last reachable=%d height=%d last y=%d\n",
                         updated, scrollable, swatchReachable, menu->height(), last ? menu->actionGeometry(last).top() : 0);
        menu->close();
        return updated && scrollable && swatchReachable;
    };
    if (!check(picker)) return false;
    QMenu native;
    native.setAttribute(Qt::WA_DontShowOnScreen);
    const auto trackColor = native.addMenu("Change Track Color");
    const auto laneMenu = Unbound::LaneColorMenu::insertAfter(native, *trackColor->menuAction(),
                                                             palette, selection, metadata);
    if (!laneMenu) return false;
    laneMenu->popup(QPoint(100, 100));
    return check(laneMenu);
}

static bool paintsOnlyLaneBackground(const Unbound::ColorPreset &swatch) {
    const QRect lane(0, 0, 120, 38);
    const QRect clip(24, 8, 26, 20);
    const QColor gray(42, 42, 46), foreground(75, 173, 207);
    Unbound::LaneColor assignment{swatch, 15, "crosshatch"};
    assignment.swatch.stops = {{"left", Qt::red, 0., 1.}, {"right", Qt::blue, 1., 1.}};
    Unbound::LaneColorPaint paint;
    const auto capture = [&](bool partial, int opacity, int textureScale = 100) {
        auto next = assignment;
        next.opacity = opacity;
        next.textureScale = textureScale;
        QImage image(120, 50, QImage::Format_ARGB32_Premultiplied);
        image.fill(gray);
        QPainter painter(&image);
        if (partial) {
            paint.draw(painter, lane, QRect(0, 0, 60, 38), next);
            paint.draw(painter, lane, QRect(60, 0, 60, 38), next);
        } else {
            paint.draw(painter, lane, lane, next);
        }
        painter.fillRect(clip, foreground);
        painter.fillRect(QRect(80, 0, 1, 38), Qt::white);
        painter.end();
        return image;
    };
    const auto full = capture(false, 15);
    const auto zero = capture(false, 0);
    const auto partial = capture(true, 15);
    const auto largerPattern = capture(false, 15, 200);
    int maximumDifference = 0;
    for (int y = 0; y < full.height(); ++y)
        for (int x = 0; x < full.width(); ++x) {
            const auto a = full.pixelColor(x, y), b = partial.pixelColor(x, y);
            maximumDifference = qMax(maximumDifference, qMax(qAbs(a.red() - b.red()),
                qMax(qAbs(a.green() - b.green()), qAbs(a.blue() - b.blue()))));
        }
    // Independently rasterized gradient spans may round an 8-bit channel by one.
    return maximumDifference <= 1 && full.pixelColor(5, 5) != gray &&
        full.pixelColor(5, 5).red() > full.pixelColor(110, 5).red() &&
        largerPattern != full && largerPattern.pixelColor(clip.center()) == foreground &&
        zero.pixelColor(5, 5) == gray && full.pixelColor(5, 40) == gray &&
        full.pixelColor(clip.center()) == foreground && full.pixelColor(80, 15) == Qt::white;
}

static bool paintsResizedLaneInFirstCapture(const Unbound::ColorPreset &swatch) {
    using namespace Unbound;
    QGraphicsScene scene;
    QGraphicsView view(&scene);
    auto presentation = TimelineLanePresentation::ensure(&view);
    const QRect oldLane(0, 0, 100, 20), resizedLane(0, 15, 100, 30);
    const QRect area(0, 0, 100, 60), clip(30, 18, 10, 10);
    const QColor background("#282828"), foreground("#105e79");
    QRect observed = oldLane;
    presentation->setProjection(&scene, [&] {
        presentation->publish(&scene, {{observed, observed, background, {swatch, 45, {}}}});
    });
    presentation->refreshProjection();

    int captures = 0;
    const auto native = [&](QPainter *painter) {
        ++captures;
        painter->fillRect(resizedLane, background);
        painter->fillRect(clip, foreground);
        observed = resizedLane;
    };
    QImage image(area.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter target(&image);
    TimelineClipColorPaint paint;
    LaneBackgroundReplay lanes;
    lanes.setUnderlays(presentation->current());
    if (paint.render(&view, &target, native, &lanes, area)) return false;
    observed = oldLane;
    captures = 0;
    if (!paint.renderProjected(&view, &target, native, lanes, presentation, area) || captures != 2)
        return false;
    target.end();
    return image.pixelColor(5, 25) != background && image.pixelColor(5, 25).alpha() == 255 &&
        image.pixelColor(5, 8).alpha() == 0 && image.pixelColor(clip.center()) == foreground;
}

static bool replaysNativeBackgroundBeforeForeground(const Unbound::ColorPreset &swatch) {
    const QRect section(0, 0, 120, 52), first(0, 0, 120, 18), second(0, 18, 120, 18);
    const QRect clip(24, 8, 26, 20);
    const QColor gray(42, 42, 46);
    using namespace Unbound::TimelineEditLaneFill;
    const QColor timelineGray("#28282e");
    const QJsonArray editFills{
        QJsonObject{{"rect", QJsonArray{260, 344, 724, 30}}, {"color", timelineGray.name()}},
        QJsonObject{{"rect", QJsonArray{260, 347, 724, 427}}, {"color", timelineGray.name()}}
    };
    for (const int height : {27, 116}) {
        const auto match = last(QRectF(260, 347, 724, height), editFills, Surface::Body);
        if (match.rect != QRectF(260, 347, 724, 427) || match.color != timelineGray) return false;
    }
    const QRectF neutralLane(260, 41, 1457, 96), neutralHeader(0, 41, 260, 96);
    const QJsonArray neutralFills{
        QJsonObject{{"rect", QJsonArray{0, 41, 1728, 96}}, {"color", "#212121"}},
        QJsonObject{{"rect", QJsonArray{260, 41, 1457, 96}}, {"color", "#282828"}},
        QJsonObject{{"rect", QJsonArray{0, 41, 5, 96}}, {"color", "#212121"}}
    };
    const auto body = last(neutralLane, neutralFills, Surface::Body);
    const auto header = last(neutralHeader, neutralFills, Surface::Header);
    const auto gutter = last(neutralHeader, neutralFills, Surface::Header, true);
    if (body.rect != neutralLane || body.color != QColor("#282828") ||
        header.color != QColor("#212121") || gutter.rect != QRectF(0, 41, 5, 96) ||
        !last(neutralLane, neutralFills, Surface::Header).rect.isEmpty())
        return false;
    // Replay the native audio-section fill recorded above A5 before A5 has a
    // sample of its own. A different body or scene must not inherit the fill.
    QGraphicsScene editScene, otherScene;
    QGraphicsView editView(&editScene), audioBody, otherBody;
    const auto objectKey = [](const QObject &object) { return QString::number(quintptr(&object), 16); };
    editView.setProperty("openGateLaneBackgroundEvidence", QJsonObject{
        {"scene", objectKey(editScene)},
        {"sibling", QJsonObject{{"section", objectKey(audioBody)}, {"opaque_fill_candidates", editFills}}}
    });
    const auto sectionFills = Unbound::TimelineEditLaneBackgroundProbe::sectionCandidates(editView, audioBody);
    if (last(QRectF(260, 610, 724, 44), sectionFills, Surface::Body).rect != QRectF(260, 347, 724, 427) ||
        !Unbound::TimelineEditLaneBackgroundProbe::sectionCandidates(editView, otherBody).isEmpty())
        return false;
    editView.setScene(&otherScene);
    if (!Unbound::TimelineEditLaneBackgroundProbe::sectionCandidates(editView, audioBody).isEmpty())
        return false;
    auto blue = swatch;
    blue.color = Qt::blue;
    const auto capture = [&](const QRect &next) {
        Unbound::LaneBackgroundReplay replay;
        replay.setUnderlays({{section, first, gray, {swatch, 35, {}}},
                             {section, next, gray, {blue, 35, {}}}});
        QImage image(120, 60, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        QPainter painter(&image);
        painter.translate(0, 5);
        replay.begin(painter.deviceTransform().inverted());
        Unbound::ClipFillPaintDevice::PaintHooks hooks;
        hooks.afterNativeRect = [&](QPainter &output, const QRectF &rect, QColor color, const QTransform &transform) {
            replay.afterNativeRect(output, rect, color, transform);
        };
        Unbound::ClipFillPaintDevice::mapRectangularFills(&painter, {},
            [&](QPainter *native) {
                native->fillRect(section, gray);
                native->fillRect(section, gray);
                native->fillRect(clip, gray);
                native->fillRect(QRect(80, 0, 1, 52), Qt::white);
            }, {}, {}, hooks);
        painter.end();
        return image;
    };
    const auto painted = capture(second);
    const auto overlapped = capture(QRect(0, 15, 120, 18));
    return painted.pixelColor(5, 10).red() > gray.red() &&
        painted.pixelColor(5, 25).blue() > gray.blue() && painted.pixelColor(5, 45) == gray &&
        painted.pixelColor(35, 20) == gray && painted.pixelColor(80, 15) == Qt::white &&
        painted.pixelColor(5, 3) == Qt::black && overlapped.pixelColor(5, 10) == gray &&
        overlapped.pixelColor(5, 25) == gray;
}

static bool editContextUpdatesLanePaintAcrossLayouts(Unbound::ColorPalette &palette,
                                                     const Unbound::ColorPreset &swatch) {
    const QRectF lane(0, 0, 120, 38), clip(24, 8, 26, 20), neighbor(0, 38, 120, 12);
    const QColor gray(42, 42, 46);
    const auto reject = [](int line) {
        std::fprintf(stderr, "Edit lane context fixture failed at line %d\n", line);
        return false;
    };
    QWidget window;
    window.setObjectName("UiMainWindow");
    window.setAttribute(Qt::WA_DontShowOnScreen);
    QWidget panel(&window);
    panel.setObjectName("frameConformTimelines");
    QGraphicsView view(&panel);
    view.setObjectName("m_TiTimelineView");
    view.setSceneRect(0, 0, 140, 50);
    QGraphicsScene controlsScene;
    QGraphicsScene scene;
    auto controls = new QGraphicsView(&controlsScene);
    auto section = scene.addWidget(controls);
    section->setPos(300, 0);
    auto headerItem = new QGraphicsWidget;
    controlsScene.addItem(headerItem);
    const Unbound::TimelineNativeTrackRows::Row ownerRow{headerItem, {}, section};
    scene.addRect(lane, Qt::NoPen, gray);
    scene.addRect(neighbor, Qt::NoPen, gray);
    scene.addRect(clip, Qt::NoPen, gray)->setZValue(1.);
    view.setScene(&scene);
    view.resize(150, 60);
    // Give the native viewport a visible parent, including the uncovered
    // region used to verify native paint delivery beyond the tint mask.
    panel.resize(view.size());
    window.show();
    Unbound::NativeTimelineClipPaint overlay(&view);
    auto projection = Unbound::TimelineLanePresentation::ensure(&view);
    QByteArray saved;
    Unbound::LaneTrackSelection selection;
    selection.setTrackOrder({"clicked", "neighbor"});
    selection.click("clicked");
    Unbound::LaneColorMetadata metadata(
        [&] { return std::optional<QByteArray>{saved}; },
        [&](const QByteArray &previous, const QByteArray &next) {
            if (previous != saved) return false;
            saved = next;
            return true;
        });
    auto audio = swatch;
    audio.id = "audio-blue";
    audio.name = "Audio Blue";
    audio.color = Qt::blue;
    if (!metadata.apply({"neighbor"}, Unbound::LaneColor{audio, 30, {}})) return reject(__LINE__);
    QColor laneEvidence = gray;
    Unbound::TimelineLaneCommands::Context context{selection, metadata,
        [&] { return Unbound::TimelineEditLaneRows::controlsFor(view.scene(), ownerRow); },
        Unbound::TimelineEditLanePaint::bind(view, [&] {
            return QVector<Unbound::TimelineEditLanePaint::LaneBounds>{
                {"clicked", lane, lane.translated(0, -controls->verticalScrollBar()->value()), laneEvidence},
                {"neighbor", neighbor, neighbor, laneEvidence}};
        })};
    Unbound::PanelCommands commands(&window);
    QWidget header(&panel);
    header.setObjectName("laneFixtureHeader");
    const QPoint hit(6, 5);
    const QPoint global = header.mapToGlobal(hit);
    int managerOpens = 0;
    Unbound::ClipColorPreviewCommands colors(&window, &commands, [&] { ++managerOpens; },
        false, &palette, nullptr,
        [&](QWidget &origin, QPoint point) -> std::optional<Unbound::TimelineLaneCommands::Context> {
            if (&origin == &header && point == global) return context;
            return {};
        });
    QMenu nativeTrackMenu;
    nativeTrackMenu.setAttribute(Qt::WA_DontShowOnScreen);
    auto nativeTrackColor = nativeTrackMenu.addMenu("Change Track Color");
    QContextMenuEvent click(QContextMenuEvent::Mouse, hit, global);
    QApplication::sendEvent(&header, &click);
    nativeTrackMenu.popup(global);
    QApplication::processEvents();
    auto submenu = nativeTrackMenu.findChild<QMenu *>("openGateLaneColor");
    if (!submenu || nativeTrackMenu.actions().indexOf(submenu->menuAction()) !=
        nativeTrackMenu.actions().indexOf(nativeTrackColor->menuAction()) + 1) return reject(__LINE__);
    const auto actions = submenu->actions();
    for (auto action : actions)
        if (action->menu()) return reject(__LINE__);
    const auto manager = submenu->findChild<QAction *>("openGateLaneColorManager");
    const auto none = submenu->findChild<QAction *>("openGateLaneColorNone");
    if (!manager || !none || actions.value(0) != manager || actions.value(1) != none)
        return reject(__LINE__);
    const auto pill = submenu->findChild<QAbstractButton *>("openGateLaneColorPill");
    auto opacity = submenu->findChild<QSlider *>("openGateLaneOpacity");
    auto selectedSwatch = laneChoice(*submenu, swatch.id);
    if (!pill || !opacity || !selectedSwatch ||
        submenu->findChild<QComboBox *>("openGateLaneSwatch") || !projection->current().isEmpty())
        return reject(__LINE__);
    pill->click();
    const auto pillMenu = pill->findChild<QMenu *>("openGateLanePillMenu", Qt::FindDirectChildrenOnly);
    if (!pillMenu || pillMenu->actions().size() < 2 || !laneChoice(*pillMenu, swatch.id) ||
        Unbound::NativeClipColorMenus::matches(pillMenu) ||
        pillMenu->actions().value(0)->objectName() != "openGateLaneColorManager" ||
        pillMenu->actions().value(1)->objectName() != "openGateLaneColorNone")
        return reject(__LINE__);
    for (const auto &stock : Unbound::LaneColor::resolveSwatches())
        if (!laneChoice(*pillMenu, stock.id) || !laneChoice(*submenu, stock.id))
            return reject(__LINE__);
    pillMenu->close();
    selectedSwatch->trigger();
    const auto beforeDrag = saved;
    if (beforeDrag.isEmpty()) return reject(__LINE__);
    QList<QRectF> laneDamage;
    int publications = 0;
    projection->subscribe(&view, [&](const QList<QRectF> &changed) {
        laneDamage = changed;
        ++publications;
    });
    if (!projection->publish(&scene, projection->current()) || publications) return reject(__LINE__);
    opacity->setSliderDown(true);
    opacity->setSliderPosition(27);
    if (saved != beforeDrag || projection->current().size() != 2 ||
        projection->current().first().lane.opacity != 27 || laneDamage != QList<QRectF>{lane} ||
        publications != 1) return reject(__LINE__);
    opacity->setSliderPosition(35);
    if (saved != beforeDrag || projection->current().first().lane.opacity != 35) return reject(__LINE__);
    opacity->setSliderDown(false);
    const auto assignments = metadata.snapshot();
    if (!assignments || assignments->size() != 2 || assignments->value("clicked").opacity != 35 ||
        !(assignments->value("neighbor").swatch == audio) || assignments->value("neighbor").opacity != 30)
        return reject(__LINE__);
    // The controls can switch scenes while the timeline view and menu still exist.
    const auto afterDrag = saved;
    saved = beforeDrag;
    Unbound::TimelineLaneCommands::refresh(context);
    if (projection->current().isEmpty() ||
        projection->current().first().lane.opacity != Unbound::LaneColor::defaultOpacity)
        return reject(__LINE__);
    saved = afterDrag;
    Unbound::TimelineLaneCommands::refresh(context);
    if (projection->current().isEmpty() || projection->current().first().lane.opacity != 35)
        return reject(__LINE__);
    controls->setScene(nullptr);
    opacity->setValue(70);
    if (saved != afterDrag) return reject(__LINE__);
    controls->setScene(&controlsScene);
    nativeTrackMenu.close();
    manager->trigger();
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (managerOpens != 1) return reject(__LINE__);
    if (!overlay.isVisible() || !overlay.testAttribute(Qt::WA_TransparentForMouseEvents)) return reject(__LINE__);
    const auto checkPaint = [&](QWidget &surface, bool tinted = true) {
        const auto image = surface.grab().toImage();
        const auto pixel = [&](QPointF at) {
            const auto point = (QPointF(view.mapFromScene(at)) * image.devicePixelRatio()).toPoint();
            return image.valid(point) ? image.pixelColor(point) : QColor{};
        };
        const auto background = pixel({6., 5.});
        return (tinted ? background.red() > gray.red() : background == gray) &&
            pixel(clip.center()) == gray;
    };
    if (!checkPaint(overlay)) return reject(__LINE__);
#ifdef Q_OS_WIN
    // Resolve can change paint-only state such as a playhead without modifying
    // scene items. The native viewport's damage must refresh the tinted replay.
    class PaintOnlyMarker : public QGraphicsRectItem {
    public:
        explicit PaintOnlyMarker(const QRectF &bounds) : QGraphicsRectItem(bounds) {}
        void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override {
            painter->fillRect(QRectF(position, 0, 2, 38), Qt::red);
        }
        int position = 10;
    };
    auto marker = new PaintOnlyMarker(lane);
    marker->setZValue(20);
    scene.addItem(marker);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    const auto markerPixel = [&](int x) {
        const auto image = overlay.grab().toImage();
        const auto point = (QPointF(view.mapFromScene(QPointF(x, 5))) * image.devicePixelRatio()).toPoint();
        return image.valid(point) ? image.pixelColor(point) : QColor{};
    };
    if (markerPixel(10) != QColor(Qt::red)) return reject(__LINE__);
    marker->position = 90;
    view.viewport()->repaint();
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (markerPixel(10) == QColor(Qt::red) || markerPixel(90) != QColor(Qt::red)) return reject(__LINE__);
    // A native view with deferred automatic updates must still receive damage
    // outside the colored replay. Merely moving the replay leaves a split line.
    class NativeDamageProbe : public QObject {
    public:
        QRect uncovered;
        int paints = 0;
    protected:
        bool eventFilter(QObject *, QEvent *event) override {
            if (event->type() == QEvent::Paint && static_cast<QPaintEvent *>(event)->region().intersects(uncovered))
                ++paints;
            return false;
        }
    } nativeDamage;
    auto outside = scene.addRect(QRectF(122, 5, 5, 10), Qt::NoPen, gray);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    const auto mode = view.viewportUpdateMode();
    view.setViewportUpdateMode(QGraphicsView::NoViewportUpdate);
    nativeDamage.uncovered = view.mapFromScene(outside->rect()).boundingRect().intersected(view.viewport()->rect());
    if (nativeDamage.uncovered.isEmpty()) return reject(__LINE__);
    view.viewport()->installEventFilter(&nativeDamage);
    outside->setBrush(Qt::blue);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    view.viewport()->removeEventFilter(&nativeDamage);
    view.setViewportUpdateMode(mode);
    if (!nativeDamage.paints) return reject(__LINE__);
    scene.removeItem(outside);
    delete outside;
    scene.removeItem(marker);
    delete marker;
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
#endif
    const auto both = overlay.grab().toImage();
    const auto audioPixel = (QPointF(view.mapFromScene(neighbor.center())) * both.devicePixelRatio()).toPoint();
    if (!both.valid(audioPixel) || both.pixelColor(audioPixel).blue() <= gray.blue())
        return reject(__LINE__);
    laneEvidence = Qt::cyan;
    if (!projection->refreshProjection()) return reject(__LINE__);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (!checkPaint(*view.viewport(), false)) return reject(__LINE__);
    laneEvidence = gray;
    if (!projection->refreshProjection()) return reject(__LINE__);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (!checkPaint(overlay)) return reject(__LINE__);

    // Scroll the nested view directly. No root scroll or assignment write
    // should be needed to update the overlay mask in native-tray mode.
    controls->setSceneRect(0, 0, 100, 1000);
    controls->verticalScrollBar()->setValue(0);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    const auto beforeScroll = overlay.mask();
    controls->verticalScrollBar()->setValue(8);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    const auto scrolled = projection->current();
    if (scrolled.isEmpty() || scrolled.first().laneBounds != lane.translated(0, -8) ||
        overlay.mask() == beforeScroll) {
        qWarning() << "Nested scroll" << controls->verticalScrollBar()->value()
                   << "lane" << (scrolled.isEmpty() ? QRectF{} : scrolled.first().laneBounds)
                   << "mask" << beforeScroll << overlay.mask();
        return reject(__LINE__);
    }
    controls->verticalScrollBar()->setValue(0);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (overlay.mask() != beforeScroll || !checkPaint(overlay)) return reject(__LINE__);

    bool managedPainted = false;
    {
        Unbound::TimelineContentViewport managed(&view, &panel);
        managed.resize(150, 60);
        managed.configure(1., 0., 0., false);
        managed.show();
        for (int i = 0; i < 8; ++i) QApplication::processEvents();
        managedPainted = Unbound::TimelineLanePresentation::ensure(&view) == projection &&
            !overlay.isVisible() && checkPaint(*managed.presentation());
        // Exercise direct presentation updates separately from the command projection.
        projection->setProjection(&scene, {});
        const bool cleared = projection->publish(&scene, {});
        for (int i = 0; i < 8; ++i) QApplication::processEvents();
        managedPainted = managedPainted && cleared && checkPaint(*managed.presentation(), false);
        const bool repainted = projection->publish(&scene, {{lane, lane, gray, {swatch, 15, {}}}});
        for (int i = 0; i < 8; ++i) QApplication::processEvents();
        managedPainted = managedPainted && repainted && checkPaint(*managed.presentation());
        view.setParent(&panel);
    }
    view.resize(150, 60);
    view.show();
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (!managedPainted || !overlay.isVisible() || !checkPaint(overlay)) return reject(__LINE__);

    QGraphicsScene other;
    view.setScene(&other);
    if (projection->publish(&scene, {}) || !projection->current().isEmpty()) return reject(__LINE__);
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    return !overlay.isVisible();
}

static bool canEditHandedOffSwatchWithoutLocalPreset(Unbound::ColorPalette &palette) {
    const QByteArray imported = R"({
        "schema":1,"tracks":{"disposable-audio-1":{
            "schema":1,"opacity":45,"textureOverride":"crosshatch","swatch":{
                "id":"stock-round-trip-sw","name":"Stock Handoff Gradient","category":"disposable",
                "hex":"#d31759","end":"#27a5b5","opacity":100,"finish":"grain",
                "finishStrength":45,"angle":90,"stops":[
                    {"id":"left","hex":"#d31759","position":0,"opacity":100},
                    {"id":"right","hex":"#27a5b5","position":100,"opacity":80}
                ]
            }
        }}
    })";
    if (palette.find("stock-round-trip-sw")) return false;
    QByteArray saved = imported;
    Unbound::LaneColorMetadata metadata(
        [&] { return std::optional<QByteArray>{saved}; },
        [&](const QByteArray &expected, const QByteArray &next) {
            if (expected != saved) return false;
            saved = next;
            return true;
        });
    Unbound::LaneTrackSelection selection;
    selection.setTrackOrder({"disposable-audio-1"});
    selection.click("disposable-audio-1");
    QMenu menu;
    auto trackColor = menu.addMenu("Change Track Color");
    auto lane = Unbound::LaneColorMenu::insertAfter(menu, *trackColor->menuAction(), palette,
                                                   selection, metadata);
    if (!lane) return false;
    auto swatchName = lane->findChild<QLabel *>("openGateLaneSwatchName");
    auto texture = lane->findChild<QAbstractButton *>("openGateLaneTexturePill");
    auto opacity = lane->findChild<QSlider *>("openGateLaneOpacity");
    const auto initial = metadata.inspect(selection.keys());
    if (!swatchName || !texture || !opacity || !initial || !initial->color ||
        swatchName->text() != "Stock Handoff Gradient" || opacity->value() != 45 ||
        texture->toolTip() != "Medium crosshatch") return false;
    opacity->setValue(20);
    const auto updated = metadata.inspect(selection.keys());
    return updated && updated->color && updated->color->opacity == 20 &&
        updated->color->swatch == initial->color->swatch &&
        updated->color->textureOverride == initial->color->textureOverride;
}

static bool trackContextRetainsSelectionBatch() {
    QGraphicsScene first, second;
    Unbound::TimelineEditLaneSelection selected;
    selected.sync(&first, {"V2", "V1", "A1", "A2"});
    selected.press("V1", Qt::NoModifier);
    selected.press("A2", Qt::ShiftModifier);
    if (selected.context("A1").keys() != QStringList{"V1", "A1", "A2"} ||
        !selected.context("unknown").keys().isEmpty()) return false;
    selected.press("A1", Qt::ControlModifier);
    if (selected.context("A2").keys() != QStringList{"V1", "A2"}) return false;
    if (selected.context("V2").keys() != QStringList{"V2"} ||
        selected.context("A2").keys() != QStringList{"V1", "A2"}) return false;
    selected.sync(&second, {"V2", "A1"});
    return selected.context("A1").keys() == QStringList{"A1"};
}

static bool selectorReadsPointerModifiers() {
    QGraphicsScene scene;
    Unbound::TimelineEditLaneSelection selection;
    selection.sync(&scene, {"A1", "A2", "A3"});
    Unbound::TimelineLaneSelectionButton button(nullptr);
    button.resize(24, 24);
    QObject::connect(&button, &QAbstractButton::clicked, &button,
        [&] { selection.press("A3", button.selectionModifiers()); });
    const auto click = [&](Qt::KeyboardModifiers modifiers) {
        QMouseEvent press(QEvent::MouseButtonPress, QPointF(12, 12), Qt::LeftButton,
                          Qt::LeftButton, modifiers);
        QMouseEvent release(QEvent::MouseButtonRelease, QPointF(12, 12), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&button, &press);
        QApplication::sendEvent(&button, &release);
    };
    selection.press("A1", Qt::NoModifier);
    click(Qt::ShiftModifier);
    if (selection.keys() != QStringList{"A1", "A2", "A3"}) return false;
    click(Qt::ControlModifier);
    if (selection.keys() != QStringList{"A1", "A2"}) return false;
    click(Qt::NoModifier);
    if (selection.keys() != QStringList{"A3"}) return false;
    click(Qt::NoModifier);
    if (selection.hasSelection()) return false;

    selection.sync(&scene, {"A1", "A2", "A3", "A4"});
    using Phase = Unbound::TimelineLaneSelectionButton::SweepPhase;
    button.setSweepHandler([&](QPoint global, Phase phase) {
        if (phase == Phase::Begin) selection.beginSweep("A3");
        const auto row = global.y() < 30 ? "A1" : global.y() < 60 ? "A2" :
            global.y() < 90 ? "A3" : "A4";
        selection.sweepTo(row);
        if (phase == Phase::End) selection.endSweep();
    });
    const auto pointer = [&](QEvent::Type type, int x, int y) {
        const auto changed = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
        const auto held = type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
        QMouseEvent event(type, QPointF(x, y - 60), QPointF(x, y), changed, held, Qt::NoModifier);
        QApplication::sendEvent(&button, &event);
    };
    pointer(QEvent::MouseButtonPress, 12, 72);
    pointer(QEvent::MouseMove, 300, 17);
    if (selection.keys() != QStringList{"A1", "A2", "A3"}) return false;
    pointer(QEvent::MouseMove, 260, 45);
    if (selection.keys() != QStringList{"A2", "A3"}) return false;
    pointer(QEvent::MouseButtonRelease, 260, 45);
    if (selection.keys() != QStringList{"A2", "A3"}) return false;
    pointer(QEvent::MouseButtonPress, 12, 72);
    pointer(QEvent::MouseMove, 300, 45);
    pointer(QEvent::MouseButtonRelease, 300, 45);
    if (selection.hasSelection()) return false;

    pointer(QEvent::MouseButtonPress, 12, 72);
    pointer(QEvent::MouseMove, 320, 108);
    pointer(QEvent::MouseButtonRelease, 320, 108);
    return selection.keys() == QStringList{"A3", "A4"};
}

static bool indexSelectionRequiresTrackIdentity(const Unbound::ColorPalette &palette) {
    const QString first = "fc452e23-590a-4b01-8ecb-6c92dcb220c0";
    const QString second = "f5aae5b1-092e-40fb-9d48-550a9d6b5c86";
    QStandardItemModel model(3, 2);
    for (int row = 0; row < model.rowCount(); ++row)
        model.setData(model.index(row, 0), "Audio");
    model.setData(model.index(0, 1), first, Qt::UserRole);
    model.setData(model.index(1, 1), second, Qt::UserRole);
    // An ID visible only as a name is not a track binding.
    model.setData(model.index(2, 1), second);
    QTreeView tree;
    tree.setModel(&model);
    auto &selection = *tree.selectionModel();
    const Unbound::TimelineIndexLaneRows rows(tree, {first, second});
    if (rows.keyFor(model.index(1, 0)) != second || !rows.keyFor(model.index(2, 0)).isEmpty())
        return false;
    rows.showSelection(selection, {first, second});
    const auto selected = rows.selection(selection);
    if (!selected || selected->size() != 2 || !selected->contains(first) || !selected->contains(second))
        return false;

    QGraphicsScene scene;
    Unbound::TimelineEditLaneSelection timeline;
    timeline.sync(&scene, {first, second});
    timeline.replace(*selected, first);
    if (!timeline.hasSelection() || !timeline.selected(second)) return false;
    timeline.clear();
    rows.showSelection(selection, timeline.keys());
    if (selection.hasSelection() || timeline.hasSelection()) return false;

    // Use the selection taken from the real Qt Index selection model as
    // the target of the same context-menu route used by the host adapter.
    QByteArray paint;
    int writes = 0;
    Unbound::LaneColorMetadata metadata(
        [&]() -> std::optional<QByteArray> { return paint; },
        [&](const QByteArray &previous, const QByteArray &next) {
            if (paint != previous) return false;
            paint = next;
            ++writes;
            return true;
        });
    timeline.replace(*selected, first);
    QMenu native;
    const auto stock = native.addMenu("Change Track Color");
    Unbound::TimelineLaneCommands::Context context{
        timeline.context(second), metadata, [] { return true; }, {}};
    Unbound::TimelineLaneCommands::prepare(native, *stock->menuAction(), palette, std::move(context));
    const auto lane = native.findChild<QMenu *>("openGateLaneColor");
    auto swatch = lane ? laneChoice(*lane, "resolve-stock-blue") : nullptr;
    if (!swatch || Unbound::NativeClipColorMenus::matches(lane) || palette.find("resolve-stock-blue")) return false;
    swatch->trigger();
    const auto saved = metadata.snapshot();
    if (writes != 1 || !saved || saved->size() != 2) return false;
    for (const auto &key : {first, second}) {
        const auto color = saved->value(key);
        if (color.swatch.id != "resolve-stock-blue" || color.opacity != Unbound::LaneColor::defaultOpacity ||
            color.swatch.color != QColor("#4376A1")) return false;
    }

    model.setData(model.index(2, 1), second, Qt::UserRole);
    const Unbound::TimelineIndexLaneRows duplicate(tree, {first, second});
    if (duplicate.keyFor(model.index(0, 0)) != first ||
        !duplicate.keyFor(model.index(1, 0)).isEmpty() || !duplicate.keyFor(model.index(2, 0)).isEmpty())
        return false;
    model.setHeaderData(0, Qt::Horizontal, "#");
    model.setData(model.index(0, 0), "A2");
    model.setData(model.index(1, 0), "A1");
    model.setData(model.index(2, 0), "Bus 1");
    for (int row = 0; row < model.rowCount(); ++row)
        model.setData(model.index(row, 1), QVariant{}, Qt::UserRole);
    const QMap<QString, QString> numbers{{"A1", first}, {"A2", second}};
    const Unbound::TimelineIndexLaneRows numbered(tree, {first, second}, numbers);
    if (numbered.keyFor(model.index(0, 1)) != second || numbered.keyFor(model.index(1, 1)) != first ||
        !numbered.keyFor(model.index(2, 1)).isEmpty()) return false;
    model.setData(model.index(1, 1), second, Qt::UserRole);
    const Unbound::TimelineIndexLaneRows conflicting(tree, {first, second}, numbers);
    return conflicting.matchedTracks() == 0;
}

static bool surfaceTintKeepsFixedOpacity() {
    using namespace Unbound;
    ColorPreset swatch;
    swatch.color = QColor("#843561");
    swatch.opacity = .74;
    swatch.angle = 90;
    swatch.texture = QStringLiteral("grain");
    swatch.stops = {{"left", Qt::red, 0, 1}, {"center", Qt::green, .5, .4},
                    {"right", Qt::blue, 1, 1}};
    auto lane = LaneColor::fromSwatch(swatch);
    if (lane.opacity != 21 || lane.swatch.opacity != .74 || lane.appearance().opacity != 1 ||
        LaneColor::fromSwatch(LaneColor::resolveSwatches().first()).opacity != 21) return false;
    lane.opacity = 0;
    const auto header = laneSurfaceTint(lane, LaneTintSurface::TrackHeader);
    const auto mixer = laneSurfaceTint(lane, LaneTintSurface::MixerStrip);
    lane.opacity = 100;
    lane.textureScale = 300;
    auto expectedMixer = header.swatch;
    expectedMixer.angle = 180;
    QImage image(32, 128, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::black);
    {
        QPainter painter(&image);
        const QRectF bounds(image.rect());
        LaneColorPaint().draw(painter, bounds, bounds, mixer);
    }
    const auto top = image.pixelColor(16, 1);
    const auto bottom = image.pixelColor(16, 126);
    return top.red() > top.blue() && bottom.blue() > bottom.red() &&
        image.pixelColor(1, 64) == image.pixelColor(30, 64) &&
        header.swatch.angle == swatch.angle && header.opacity == 8 && mixer.opacity == 20 &&
        header.swatch.stops.size() == 3 && header.swatch.stops.at(1).color == Qt::green &&
        mixer.swatch == expectedMixer && mixer.swatch.color == swatch.color &&
        header.appearance().texture == "flat" &&
        laneSurfaceTint(lane, LaneTintSurface::TrackHeader).json() == header.json() &&
        laneSurfaceTint(lane, LaneTintSurface::MixerStrip).json() == mixer.json();
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (!surfaceTintKeepsFixedOpacity()) return 99;
    Unbound::ColorPreset handoffSwatch;
    handoffSwatch.id = "handoff-swatch";
    handoffSwatch.name = "Handoff Swatch";
    handoffSwatch.category = "custom";
    if (!OpenGateTest::laneHandoffKeepsTrackIdentity(handoffSwatch)) {
        std::fputs("Lane handoff fixture failed\n", stderr);
        return 97;
    }
    QTemporaryDir files;
    Unbound::ColorPalette palette(files.path() + "/Colors.json");
    Unbound::ColorPreset flatRed;
    flatRed.id = "red";
    flatRed.name = "Red";
    flatRed.category = "custom";
    if (!palette.replace({{{"custom", "Your Presets"}}, {flatRed}}).isEmpty()) return 98;
    QMenu menu;
    menu.addAction("Change Track Type");
    auto trackColor = menu.addMenu("Change Track Color");
    auto next = menu.addAction("Delete Track");
    Unbound::LaneTrackSelection selection;
    selection.setTrackOrder({"V2", "V1", "S1", "A1", "A2", "A3"});
    selection.click("V1");
    selection.click("A2", false, true);
    if (selection.keys() != QStringList{"V1", "S1", "A1", "A2"}) return 10;
    selection.click("S1", true);
    if (selection.keys() != QStringList{"V1", "A1", "A2"}) return 11;
    selection.click("A3", true);
    if (selection.keys() != QStringList{"V1", "A1", "A2", "A3"}) return 12;
    selection.click("V2", true, true);
    if (selection.keys() != QStringList{"V2", "V1", "S1", "A1", "A2", "A3"}) return 13;
    selection.setTrackOrder({"V2", "V1", "S1", "A3", "A1"});
    if (selection.keys() != QStringList{"V2", "V1", "S1", "A3", "A1"}) return 14;
    selection.clear();
    QByteArray savedDocument;
    int commits = 0;
    const auto read = [&] { return std::optional<QByteArray>{savedDocument}; };
    const auto compareAndReplace = [&](const QByteArray &expected, const QByteArray &nextValue) {
        if (savedDocument != expected) return false;
        ++commits;
        savedDocument = nextValue;
        return true;
    };
    Unbound::LaneColorMetadata metadata(read, compareAndReplace);
    if (Unbound::LaneColorMenu::insertAfter(menu, *trackColor->menuAction(), palette,
            selection, metadata)) return 15;
    selection.click("S1");
    selection.click("A1", false, true);
    const auto batch = selection.keys();
    const auto red = palette.find("red");
    if (!red || !metadata.apply({"S1", "V2"}, Unbound::LaneColor{*red, 70, {}})) return 16;
    auto incoming = QJsonDocument::fromJson(savedDocument).object();
    auto incomingRows = incoming["tracks"].toObject();
    auto otherLane = incomingRows["V2"].toObject();
    otherLane["futureLaneField"] = true;
    incomingRows["V2"] = otherLane;
    incoming["tracks"] = incomingRows;
    incoming["futureManifestField"] = "round-tripped";
    savedDocument = QJsonDocument(incoming).toJson(QJsonDocument::Compact);
    commits = 0;
    QWidget header;
    const QPoint contextPoint(29, 42);
    Unbound::NativeClipColorMenus nativeMenus(&header, {}, {},
        [&](QMenu &root, QAction *nativeTrackColor, QWidget &origin, QPoint point) {
            if (&origin != &header || point != contextPoint) return false;
            return Unbound::LaneColorMenu::insertAfter(
                root, nativeTrackColor, palette, selection, metadata) != nullptr;
        });
    QMenu unanchored;
    unanchored.setAttribute(Qt::WA_DontShowOnScreen);
    unanchored.addAction("Bus Format");
    QContextMenuEvent busContext(QContextMenuEvent::Mouse, QPoint(4, 5), contextPoint);
    QApplication::sendEvent(&header, &busContext);
    unanchored.popup(contextPoint);
    QApplication::processEvents();
    const auto busLane = unanchored.findChild<QMenu *>("openGateLaneColor");
    if (!busLane || unanchored.actions().front() != busLane->menuAction()) return 33;
    unanchored.close();
    menu.setAttribute(Qt::WA_DontShowOnScreen);
    QContextMenuEvent context(QContextMenuEvent::Mouse, QPoint(4, 5), contextPoint);
    QApplication::sendEvent(&header, &context);
    menu.popup(contextPoint);
    QApplication::processEvents();
    auto lane = menu.findChild<QMenu *>("openGateLaneColor");
    if (!lane || menu.actions().indexOf(lane->menuAction()) != 2 ||
        menu.actions().value(3) != next) return 1;
    auto swatchName = lane->findChild<QLabel *>("openGateLaneSwatchName");
    auto texture = lane->findChild<QAbstractButton *>("openGateLaneTexturePill");
    auto opacity = lane->findChild<QSlider *>("openGateLaneOpacity");
    auto textureScale = lane->findChild<QSlider *>("openGateLaneTextureScale");
    if (!swatchName || !texture || !opacity || !textureScale || !opacity->isEnabled() ||
        textureScale->isEnabled() || textureScale->value() != 100) return 2;
    if (!lane->findChild<QWidget *>("openGateLaneColorPill") ||
        !lane->findChild<QWidget *>("openGateLaneTexturePill") ||
        opacity->value() != Unbound::LaneColor::defaultOpacity) return 9;
    auto redAction = laneChoice(*lane, red->id);
    if (!redAction) return 3;
    opacity->setValue(51);
    const auto partial = metadata.snapshot();
    if (commits != 1 || !partial || partial->value("S1").opacity != 51 ||
        partial->contains("A1") || partial->value("V2").opacity != 70) return 29;
    commits = 0;
    redAction->trigger();
    if (commits != 1 || !opacity->isEnabled() ||
        opacity->value() != Unbound::LaneColor::defaultOpacity) return 3;
    opacity->setSliderDown(true);
    opacity->setSliderPosition(28);
    opacity->setSliderPosition(36);
    if (commits != 1) return 24;
    opacity->setSliderDown(false);
    if (commits != 2) return 25;
    texture->click();
    auto texturePicker = texture->findChild<QMenu *>("openGateLaneTexturePicker");
    if (!texturePicker || lane->findChild<QComboBox *>("openGateLaneTexture")) return 26;
    QAction *crosshatch = nullptr;
    for (auto action : texturePicker->actions())
        if (action->property("openGateLaneTextureId") == "crosshatch") crosshatch = action;
    if (!crosshatch) return 26;
    crosshatch->trigger();
    texturePicker->close();
    if (commits != 3 || !textureScale->isEnabled()) return 26;
    textureScale->setSliderDown(true);
    textureScale->setSliderPosition(125);
    textureScale->setSliderPosition(160);
    if (commits != 3) return 27;
    textureScale->setSliderDown(false);
    const Unbound::LaneColorMetadata reopened(read, {});
    const auto loaded = reopened.inspect(batch);
    if (!loaded || loaded->mixed) return 17;
    const auto saved = loaded->color;
    if (commits != 4 || !saved || saved->opacity != 36 || saved->textureScale != 160 ||
        saved->appearance().texture != "crosshatch" || saved->swatch.id != "red") return 4;
    const auto decoded = Unbound::LaneColor::decode(saved->json());
    if (!decoded || decoded->json() != saved->json()) return 5;
    auto invalid = saved->json();
    invalid["opacity"] = 36.5;
    if (Unbound::LaneColor::decode(invalid)) return 6;
    auto none = lane->findChild<QAction *>("openGateLaneColorNone");
    if (!none || lane->actions().first() != none) return 7;
    none->trigger();
    if (swatchName->text() != "None" || opacity->isEnabled() || texture->isEnabled()) return 7;
    const auto cleared = reopened.inspect(batch);
    const auto unaffected = reopened.inspect({"V2"});
    if (commits != 5 || !cleared || cleared->mixed || cleared->color ||
        !unaffected || !unaffected->color || unaffected->color->opacity != 70) return 8;
    const auto exported = QJsonDocument::fromJson(savedDocument).object();
    if (exported["futureManifestField"] != incoming["futureManifestField"] ||
        exported["tracks"].toObject()["V2"].toObject() != otherLane) return 22;
    const Unbound::LaneColorMetadata corrupt([] { return std::optional<QByteArray>{"{"}; },
                                             compareAndReplace);
    if (corrupt.inspect(batch) || corrupt.apply(batch, saved) || commits != 5) return 18;
    menu.close();
    if (!paintsOnlyLaneBackground(*red)) return 19;
    if (!replaysNativeBackgroundBeforeForeground(*red)) return 20;
    if (!paintsResizedLaneInFirstCapture(*red)) {
        std::fprintf(stderr, "FAIL: first capture after Edit lane resize\n");
        return 20;
    }
    if (!editContextUpdatesLanePaintAcrossLayouts(palette, *red)) return 21;
    if (!canEditHandedOffSwatchWithoutLocalPreset(palette)) return 23;
    if (!trackContextRetainsSelectionBatch()) return 28;
    int clearedSelection = 0;
    QMenu collapsedTrack;
    auto stock = collapsedTrack.addMenu("Change Track Color");
    Unbound::LaneColorMenu::Hooks locked;
    locked.editable = [](const QString &key) { return key == "A1"; };
    locked.clearSelection = [&] { ++clearedSelection; };
    auto collapsed = Unbound::LaneColorMenu::insertAfter(collapsedTrack, *stock->menuAction(),
                                                        palette, selection, metadata, locked);
    if (!collapsed) return 31;
    const auto clearSelection = collapsedTrack.findChild<QAction *>("openGateClearTrackSelection");
    const auto collapsedRed = laneChoice(*collapsed, red->id);
    if (!clearSelection || !collapsedRed || !collapsedRed->isEnabled()) return 31;
    collapsedRed->trigger();
    const auto batchAfterLock = metadata.snapshot();
    if (!batchAfterLock || !batchAfterLock->contains("A1") || batchAfterLock->contains("S1"))
        return 32;
    clearSelection->trigger();
    if (clearedSelection != 1) return 33;
    if (!indexSelectionRequiresTrackIdentity(palette)) return 30;
    if (!selectorReadsPointerModifiers()) return 34;
    if (!reopenedPillUsesCurrentPalette(palette)) return 35;
    std::puts("PASS: track multiselect, lane metadata round trip, and native background-only replay");
}
