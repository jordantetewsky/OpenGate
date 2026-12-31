// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QElapsedTimer>
#include <QGraphicsRectItem>
#include <QGraphicsWidget>
#include <QTemporaryDir>
#include <cstdio>
#include "../../../src/core/timelineeditlanefillevidence.h"
#include "../../../src/core/timelineclipcolorpaint.h"

using namespace Unbound;

// Reference composition from the previous candidate, without the material cache.
static void previousPaint(QPainter &target, QRectF bounds, const LaneColor &lane, ColorPresetPaint &preset) {
    const auto style = lane.appearance();
    const double scale = target.device()->devicePixelRatioF();
    const auto pixels = QRectF(bounds.topLeft() * scale, bounds.size() * scale).toAlignedRect();
    QImage layer(pixels.size(), QImage::Format_ARGB32_Premultiplied);
    layer.setDevicePixelRatio(scale);
    layer.fill(Qt::transparent);
    const auto origin = QPointF(pixels.topLeft()) / scale;
    {
        QPainter painter(&layer);
        painter.translate(-origin);
        preset.fill(painter, bounds, style, bounds, false);
        preset.texture(painter, bounds, style, bounds, {}, lane.textureScale / 100.0);
    }
    target.save();
    target.setClipRect(bounds, Qt::IntersectClip);
    target.setOpacity(lane.opacity / 100.0);
    target.drawImage(origin, layer);
    target.restore();
}

static bool materialChecks() {
    LaneColorPaint optimized;
    ColorPresetPaint reference;
    ColorPreset preset;
    preset.color = QColor(80, 135, 155);
    preset.texture = "grain";
    preset.stops = {{"left", QColor(31, 90, 110), 0., 1.}, {"right", QColor(180, 80, 70), 1., 1.}};
    preset.angle = 31;
    preset.strength = .75;
    LaneColor lane = LaneColor::fromSwatch(preset);
    for (double dpr : {1., 1.5, 2.}) {
        QImage before(QSize(900, 720) * dpr, QImage::Format_ARGB32_Premultiplied);
        before.setDevicePixelRatio(dpr);
        QImage after = before;
        for (int i = 0; i < 80; ++i) {
            const QRectF row(3.25, double(i % 8) * 80 + .5, 850.5, 76.25);
            lane.opacity = 15 + (i % 5) * 13;
            lane.textureScale = 100 + (i % 2) * 50;
            before.fill(QColor(40, 40, 46)); after.fill(QColor(40, 40, 46));
            { QPainter painter(&before); previousPaint(painter, row, lane, reference); }
            { QPainter painter(&after); optimized.draw(painter, row, row, lane); }
            if (before != after) { std::fprintf(stderr, "Raster differs at DPR %.2f row %d\n", dpr, i); return false; }
        }
    }
    lane.opacity = 35; lane.textureScale = 100;
    QImage target(1600, 1000, QImage::Format_ARGB32_Premultiplied);
    auto measure = [&](bool cached) {
        QElapsedTimer timer; timer.start();
        for (int frame = 0; frame < 25; ++frame) {
            target.fill(QColor(40, 40, 46)); QPainter painter(&target);
            for (int row = 0; row < 80; ++row) {
                const QRectF bounds(0, (row - frame) * 30, 1600, 30);
                if (!QRectF(target.rect()).intersects(bounds)) continue;
                if (cached) optimized.draw(painter, bounds, bounds, lane);
                else previousPaint(painter, bounds, lane, reference);
            }
        }
        return timer.nsecsElapsed() / 1000000.0;
    };
    const auto before = measure(false), after = measure(true);
    std::printf("80-track tinted scroll material benchmark: previous %.2f ms, cached %.2f ms (25 frames)\n", before, after);
    return true;
}

static bool sectionAndClipChecks() {
    QGraphicsScene scene, headers;
    QGraphicsView view(&scene), section(&headers);
    view.setAttribute(Qt::WA_DontShowOnScreen);
    scene.setSceneRect(0, 0, 1600, 80 * 32);
    view.resize(1000, 720); view.show(); QApplication::processEvents();
    auto first = new QGraphicsWidget; headers.addItem(first);
    auto next = new QGraphicsWidget; headers.addItem(next);
    const auto key = [](const QObject *object) { return QString::number(quintptr(object), 16); };
    const QRectF bounds(260, 0, 740, 720);
    const auto candidate = QJsonObject{{"rect", QJsonArray{260, 0, 740, 720}}, {"color", "#28282e"}};
    view.setProperty("openGateLaneBackgroundEvidence", QJsonObject{{"scene", key(&scene)},
        {key(first), QJsonObject{{"section", key(&section)}, {"opaque_fill_candidates", QJsonArray{candidate}}}}});
    TimelineEditLaneFillEvidence evidence(view);
    using namespace TimelineEditLaneFill;
    if (evidence.match(*next, QRectF(260, 32, 740, 32), Surface::Body, &section).rect != bounds ||
        !evidence.match(*next, QRectF(260, 32, 740, 32), Surface::Body, nullptr).rect.isEmpty() ||
        !evidence.match(*next, QRectF(260, 32, 740, 32), Surface::Header, &section).rect.isEmpty()) return false;

    auto stored = view.property("openGateLaneBackgroundEvidence").toJsonObject();
    stored[key(first) + "-header"] = QJsonObject{{"native_strip", QJsonArray{0, 64, 260, 32}},
        {"opaque_fill_candidates", QJsonArray{QJsonObject{{"rect", QJsonArray{4, 64, 7, 31}}, {"color", "#212126"}}}}};
    view.setProperty("openGateLaneBackgroundEvidence", stored);
    const auto gutter = evidence.match(*first, QRectF(0, 100, 260, 59), Surface::Header, &section, true, QRectF(0, 100, 260, 60));
    if (gutter.rect != QRectF(4, 100, 7, 59)) return false;
    auto bindings = TimelineClipColorBindings::ensure(&view);
    {
        auto batch = TimelineClipColorBindings::RepaintBatch(bindings);
        for (int track = 0; track < 80; ++track) for (int clip = 0; clip < 120; ++clip) {
            auto item = new QGraphicsWidget;
            scene.addItem(item); item->setGeometry(QRectF(clip * 32, track * 32, 28, 28));
            if (!bindings->apply(&view, item, QColor(80, 135, 155))) return false;
        }
    }
    const auto all = bindings->regions();
    const QRectF capture(view.mapToScene(view.viewport()->rect()).boundingRect().topLeft(), QSizeF(500, 160));
    const auto partial = bindings->regions(capture);
    int expected = 0;
    for (const auto &region : all) if (region.visible.intersects(capture)) ++expected;
    if (partial.isEmpty() || partial.size() != expected || partial.size() >= all.size()) return false;
    // Exercise cell boundaries, clipped bodies, thin adjacent clips and
    // overlapping colors against the unindexed ownership rules.
    auto samples=partial;
    samples.append({QRectF(-2,63,4,20),Qt::red});
    samples.append({QRectF(2,63,2,20),Qt::green});
    samples.append({QRectF(127,128,4,20),Qt::blue});
    samples.append({QRectF(127,128,4,20),Qt::yellow});
    ClipRegionIndex index;
    index.reset(samples);
    for(const auto &sample:samples) {
        for(const auto &tile:{sample.rect,sample.rect.adjusted(-1,0,1,0),
                              QRectF(sample.rect.right()-1,sample.rect.top(),2,4)}) {
            if(clipPrimitiveOwner(samples,tile)!=clipPrimitiveOwner(samples,tile,false,&index) ||
               clipRegionReplacement(tile,Qt::blue,samples)!=clipRegionReplacement(tile,Qt::blue,samples,&index))
                return false;
        }
    }
    std::printf("80 tracks / 9600 bound clips: %d visible, %d in capture\n", all.size(), partial.size());
    return true;
}

static bool replayChecks() {
    QGraphicsScene scene;
    QGraphicsView view(&scene);
    auto presentation = TimelineLanePresentation::ensure(&view);
    ColorPreset preset; preset.color = Qt::red;
    const auto lane = LaneColor::fromSwatch(preset);
    const QRectF left(0, 0, 200, 100), right(0, 100, 200, 100);
    const auto native = QColor(40, 40, 46);
    LaneBackgroundReplay::Underlays initial{{left, left, native, lane}, {right, right, native, lane}};
    auto updated = initial; updated[1].lane.opacity = 75;
    if (!TimelineLanePresentation::samePaintIn(left, initial, updated) ||
        TimelineLanePresentation::samePaintIn(right, initial, updated)) return false;
    int projections = 0, captures = 0;
    presentation->setProjection(&scene, [&] { presentation->publish(&scene, ++projections == 1 ? initial : updated); });
    QImage image(200, 200, QImage::Format_ARGB32_Premultiplied); image.fill(Qt::transparent);
    TimelineClipColorPaint paint; LaneBackgroundReplay replay;
    {
        QPainter painter(&image);
        paint.renderProjected(&view, &painter, [&](QPainter *p) { ++captures; p->fillRect(left, native); }, replay, presentation, left);
    }
    if (captures != 1 || image.pixelColor(50, 50).red() <= native.red()) return false;
    projections = captures = 0;
    {
        QPainter painter(&image);
        paint.renderProjected(&view, &painter, [&](QPainter *p) { ++captures; p->fillRect(right, native); }, replay, presentation, right);
    }
    return captures == 2 && image.pixelColor(50, 150).red() > image.pixelColor(50, 50).red();
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir logs; qputenv("UNBOUND_DIAGNOSTICS_DIR", logs.path().toUtf8());
    // The reference raster always includes texture. Do not consult the user's
    // display preference when comparing against that reference.
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",logs.filePath("ColorDisplay.json").toUtf8());
    if (!materialChecks() || !sectionAndClipChecks() || !replayChecks()) return 1;
    std::puts("PASS: pixel-equivalent cached material and damage-specific scene replay");
}
