// SPDX-License-Identifier: MIT
#include "../../../src/core/lanecolormenu.h"
#include "../../../src/platforms/macos/nativefairlightheadercontrolsurface.h"
#include "../../../src/platforms/macos/nativefairlightheaderinput.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir temp;
    QWidget surface;
    Unbound::MacNativeFairlightHeaderControlSurface host(surface);
    Unbound::ColorPalette palette(temp.path() + "/Colors.json");
    Unbound::LaneTrackSelection selection;
    selection.setTrackOrder({"A1"});
    selection.click("A1");
    QByteArray document;
    Unbound::LaneColorMetadata metadata([&] { return std::optional<QByteArray>{document}; },
        [&](const QByteArray &before, const QByteArray &after) {
            if (before != document) return false;
            document = after;
            return true;
        });
    if (palette.state().presets.isEmpty() ||
        !metadata.apply({"A1"}, Unbound::LaneColor{palette.state().presets.first(), 21, {}})) return 1;
    auto controls = Unbound::LaneColorMenu::createControls(host, palette, selection, metadata);
    if (!controls) return 2;
    host.attach(*controls);
    host.setGeometry(26, 108, 200, controls->minimumSizeHint().height());
    const auto raster = host.renderControls();
    int transparent = 0, painted = 0;
    for (int y = 0; y < raster.height(); ++y)
        for (int x = 0; x < raster.width(); ++x)
            if (qAlpha(raster.pixel(x, y)) == 0) ++transparent;
            else ++painted;
    if (raster.isNull() || transparent < raster.width() * raster.height() / 4 ||
        !painted || !host.isHidden() || host.testAttribute(Qt::WA_NativeWindow)) {
        std::fprintf(stderr, "Invalid transparent artwork: %d transparent, %d painted\n", transparent, painted);
        return 3;
    }

    const auto slider = controls->findChild<QSlider *>("openGateLaneOpacity");
    if (!slider || !slider->isEnabled() || slider->width() < 40) return 4;
    bool changed = false;
    QObject::connect(slider, &QSlider::valueChanged, &surface, [&](int) { changed = true; });
    Unbound::MacNativeFairlightHeaderInput input;
    const auto hit = [&](QPoint point) -> QWidget * {
        return slider->rect().contains(slider->mapFrom(&surface, point)) ? slider : nullptr;
    };
    const QPoint position = slider->mapTo(&surface, QPoint(slider->width() - 3, slider->height() / 2));
    QMouseEvent press(QEvent::MouseButtonPress, position, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, position, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    if (!input.handle(surface, press, hit) || !input.handle(surface, release, hit) || !changed)
        return 5;
    if (metadata.inspect({"A1"})->color->opacity == 21) return 6;
    using Artwork = Unbound::MacNativeFairlightHeaderArtwork;
    Artwork artwork;
    Artwork::Pixmap fixture;
    fixture.resource = &surface;
    Artwork::Row row{QRect(0, 0, 250, 250), host.geometry(), fixture, false};
    if (!artwork.publish(&surface, {row}) || artwork.publish(&surface, {row}) ||
        !artwork.at(0, &surface)) return 7;
    struct Drawn { QRectF destination, source; } drawn;
    const auto draw = [](void *target, const QRectF &destination, const Artwork::Pixmap &,
                         const QRectF &source, bool) {
        *static_cast<Drawn *>(target) = {destination, source};
    };
    Artwork::paint(draw, &drawn, row, QRectF(30, 110, 20, 18));
    if (drawn.destination != QRectF(30, 110, 20, 18) ||
        drawn.source != QRectF(4, 2, 20, 18)) return 8;
    row.controls.moveTop(245);
    if (!artwork.publish(&surface, {row}) || artwork.at(0, &surface)) return 9;
    std::puts("PASS: transparent hidden Fairlight control raster, slider input, and clipped native artwork");
}
