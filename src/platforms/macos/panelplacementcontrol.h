// SPDX-License-Identifier: MIT
#pragma once
#include <QIconEngine>
#include <QPainter>
#include "../../core/panelplacementglyph.h"
#include <QToolButton>
namespace Unbound {
inline void setPlacementControl(QToolButton *button,bool floating,const QString &description) {
    button->setText({});button->setIcon(QIcon(new PanelPlacementGlyph(floating)));button->setIconSize(QSize(18,18));
    button->setToolTip(description);button->setAccessibleName(description);button->setProperty("openGateChrome",true);
}
}
