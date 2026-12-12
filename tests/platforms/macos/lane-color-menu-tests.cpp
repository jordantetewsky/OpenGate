// SPDX-License-Identifier: MIT
#include "../../../src/core/lanecolormenu.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir files;
    Unbound::ColorPalette palette(files.path() + "/Colors.json");
    QMenu menu;
    menu.addAction("Change Track Type");
    auto trackColor = menu.addMenu("Change Track Color");
    auto next = menu.addAction("Delete Track");
    int commits = 0;
    std::optional<Unbound::LaneColor> saved;
    auto lane = Unbound::LaneColorMenu::insertAfter(
        menu, *trackColor->menuAction(), palette, {}, true,
        [&](std::optional<Unbound::LaneColor> value) {
            ++commits;
            saved = std::move(value);
            return true;
        });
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
    if (commits != 2 || saved) return 8;
    std::puts("PASS: native submenu order, mixed selection, paint and opacity, serialized round trip, and None");
}
