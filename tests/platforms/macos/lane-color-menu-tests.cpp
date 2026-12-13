// SPDX-License-Identifier: MIT
#include "../../../src/core/lanecolormenu.h"
#include "../../../src/core/clipfillpaintdevice.h"
#include "../../../src/core/lanebackgroundreplay.h"
#include "../../../src/core/nativeclipcolormenus.h"
#include "../../../src/core/nativetimelineclippaint.h"
#include "../../../src/core/timelinecontentviewport.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>

static bool paintsOnlyLaneBackground(const Unbound::ColorPreset &swatch) {
    const QRect lane(0, 0, 120, 38);
    const QRect clip(24, 8, 26, 20);
    const QColor gray(42, 42, 46), foreground(75, 173, 207);
    Unbound::LaneColor assignment{swatch, 15, "crosshatch"};
    assignment.swatch.stops = {{"left", Qt::red, 0., 1.}, {"right", Qt::blue, 1., 1.}};
    Unbound::LaneColorPaint paint;
    const auto capture = [&](bool partial, int opacity) {
        auto next = assignment;
        next.opacity = opacity;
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
        zero.pixelColor(5, 5) == gray && full.pixelColor(5, 40) == gray &&
        full.pixelColor(clip.center()) == foreground && full.pixelColor(80, 15) == Qt::white;
}

static bool replaysNativeBackgroundBeforeForeground(const Unbound::ColorPreset &swatch) {
    const QRect lane(0, 0, 120, 38), clip(24, 8, 26, 20);
    const QColor gray(42, 42, 46);
    Unbound::LaneBackgroundReplay replay;
    replay.setUnderlays({{lane, lane, gray, {swatch, 35, {}}}});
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
            native->fillRect(lane, gray);
            native->fillRect(clip, gray);
            native->fillRect(QRect(80, 0, 1, 38), Qt::white);
        }, {}, {}, hooks);
    painter.end();
    return image.pixelColor(5, 10) != gray && image.pixelColor(35, 20) == gray &&
           image.pixelColor(80, 15) == Qt::white && image.pixelColor(5, 3) == Qt::black;
}

static bool originalTimelineUsesSameLanePaint(const Unbound::ColorPreset &swatch) {
    const QRectF lane(0, 0, 120, 38), clip(24, 8, 26, 20);
    const QColor gray(42, 42, 46);
    QWidget window;
    window.setObjectName("UiMainWindow");
    window.setAttribute(Qt::WA_DontShowOnScreen);
    QWidget panel(&window);
    panel.setObjectName("frameConformTimelines");
    QGraphicsView view(&panel);
    view.setObjectName("m_TiTimelineView");
    view.setSceneRect(0, 0, 140, 50);
    QGraphicsScene scene;
    scene.addRect(lane, Qt::NoPen, gray);
    scene.addRect(clip, Qt::NoPen, gray)->setZValue(1.);
    view.setScene(&scene);
    view.resize(150, 60);
    window.show();
    Unbound::NativeTimelineClipPaint overlay(&view);
    auto projection = Unbound::TimelineLanePresentation::ensure(&view);
    if (!projection->publish(&scene, {{lane, lane, gray, {swatch, 35, {}}}})) return false;
    for (int i = 0; i < 8; ++i) QApplication::processEvents();
    if (!overlay.isVisible() || !overlay.testAttribute(Qt::WA_TransparentForMouseEvents)) return false;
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
    if (!checkPaint(overlay)) return false;
    bool managedPainted = false;
    {
        Unbound::TimelineContentViewport managed(&view, &panel);
        managed.resize(150, 60);
        managed.configure(1., 0., 0., false);
        managed.show();
        for (int i = 0; i < 8; ++i) QApplication::processEvents();
        managedPainted = Unbound::TimelineLanePresentation::ensure(&view) == projection &&
            !overlay.isVisible() && checkPaint(*managed.presentation());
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
    if (!managedPainted || !overlay.isVisible() || !checkPaint(overlay)) return false;

    QGraphicsScene other;
    view.setScene(&other);
    if (projection->publish(&scene, {}) || !projection->current().isEmpty()) return false;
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
    auto swatch = lane->findChild<QComboBox *>("openGateLaneSwatch");
    auto texture = lane->findChild<QComboBox *>("openGateLaneTexture");
    auto opacity = lane->findChild<QSlider *>("openGateLaneOpacity");
    auto apply = lane->findChild<QPushButton *>("openGateApplyLaneColor");
    const auto initial = metadata.inspect(selection.keys());
    if (!swatch || !texture || !opacity || !apply || !initial || !initial->color ||
        swatch->currentText() != "Stock Handoff Gradient" || opacity->value() != 45 ||
        texture->currentData() != "crosshatch") return false;
    opacity->setValue(20);
    apply->click();
    const auto updated = metadata.inspect(selection.keys());
    return updated && updated->color && updated->color->opacity == 20 &&
        updated->color->swatch == initial->color->swatch &&
        updated->color->textureOverride == initial->color->textureOverride;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir files;
    Unbound::ColorPalette palette(files.path() + "/Colors.json");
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
        [&](QMenu &root, QAction &nativeTrackColor, QWidget &origin, QPoint point) {
            if (&origin == &header && point == contextPoint)
                Unbound::LaneColorMenu::insertAfter(root, nativeTrackColor, palette, selection, metadata);
        });
    menu.setAttribute(Qt::WA_DontShowOnScreen);
    QContextMenuEvent context(QContextMenuEvent::Mouse, QPoint(4, 5), contextPoint);
    QApplication::sendEvent(&header, &context);
    menu.popup(contextPoint);
    QApplication::processEvents();
    auto lane = menu.findChild<QMenu *>("openGateLaneColor");
    if (!lane || menu.actions().indexOf(lane->menuAction()) != 2 ||
        menu.actions().value(3) != next) return 1;
    auto swatch = lane->findChild<QComboBox *>("openGateLaneSwatch");
    auto texture = lane->findChild<QComboBox *>("openGateLaneTexture");
    auto opacity = lane->findChild<QSlider *>("openGateLaneOpacity");
    auto apply = lane->findChild<QPushButton *>("openGateApplyLaneColor");
    if (!swatch || !texture || !opacity || !apply || apply->isEnabled()) return 2;
    if (!lane->findChild<QWidget *>("openGateLaneColorPill") ||
        !lane->findChild<QWidget *>("openGateLaneTexturePill") || opacity->value() != 15) return 9;
    swatch->setCurrentIndex(swatch->findText("Red"));
    opacity->setValue(36);
    texture->setCurrentIndex(texture->findData("crosshatch"));
    if (commits || !apply->isEnabled()) return 3;
    apply->click();
    const Unbound::LaneColorMetadata reopened(read, {});
    const auto loaded = reopened.inspect(batch);
    if (!loaded || loaded->mixed) return 17;
    const auto saved = loaded->color;
    if (commits != 1 || !saved || saved->opacity != 36 ||
        saved->appearance().texture != "crosshatch" || saved->swatch.id != "red") return 4;
    const auto decoded = Unbound::LaneColor::decode(saved->json());
    if (!decoded || decoded->json() != saved->json()) return 5;
    auto invalid = saved->json();
    invalid["opacity"] = 36.5;
    if (Unbound::LaneColor::decode(invalid)) return 6;
    swatch->setCurrentIndex(swatch->findText("None"));
    if (opacity->isEnabled() || texture->isEnabled()) return 7;
    apply->click();
    const auto cleared = reopened.inspect(batch);
    const auto unaffected = reopened.inspect({"V2"});
    if (commits != 2 || !cleared || cleared->mixed || cleared->color ||
        !unaffected || !unaffected->color || unaffected->color->opacity != 70) return 8;
    const auto exported = QJsonDocument::fromJson(savedDocument).object();
    if (exported["futureManifestField"] != incoming["futureManifestField"] ||
        exported["tracks"].toObject()["V2"].toObject() != otherLane) return 22;
    const Unbound::LaneColorMetadata corrupt([] { return std::optional<QByteArray>{"{"}; },
                                             compareAndReplace);
    if (corrupt.inspect(batch) || corrupt.apply(batch, saved) || commits != 2) return 18;
    if (!paintsOnlyLaneBackground(*red)) return 19;
    if (!replaysNativeBackgroundBeforeForeground(*red)) return 20;
    if (!originalTimelineUsesSameLanePaint(*red)) return 21;
    if (!canEditHandedOffSwatchWithoutLocalPreset(palette)) return 23;
    std::puts("PASS: track multiselect, lane metadata round trip, and native background-only replay");
}
