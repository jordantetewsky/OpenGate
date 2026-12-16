// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QPainter>
#include <QKeyEvent>
#include <QMouseEvent>

namespace Unbound {
// Dedicated track selection control. The owning surface supplies the track key
// and handles the selection gesture.
class TimelineLaneSelectionButton final : public QAbstractButton {
  public:
    explicit TimelineLaneSelectionButton(QWidget *parent) : QAbstractButton(parent) {
        setObjectName("openGateLaneSelectionButton");
        setAccessibleName(tr("Select track"));
        setToolTip(tr("Select track"));
        setCheckable(true);
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_Hover);
    }

    Qt::KeyboardModifiers selectionModifiers() const { return modifiers; }

  protected:
    void mousePressEvent(QMouseEvent *event) override {
        modifiers = event->modifiers();
        QAbstractButton::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        QAbstractButton::mouseReleaseEvent(event);
        modifiers = Qt::NoModifier;
    }

    void keyPressEvent(QKeyEvent *event) override {
        modifiers = event->modifiers();
        QAbstractButton::keyPressEvent(event);
    }

    void keyReleaseEvent(QKeyEvent *event) override {
        QAbstractButton::keyReleaseEvent(event);
        modifiers = Qt::NoModifier;
    }

    void nextCheckState() override {} // The timeline supplies the selected state.

    bool event(QEvent *event) override {
        if (event->type() == QEvent::HoverEnter || event->type() == QEvent::HoverLeave)
            update();
        return QAbstractButton::event(event);
    }

    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(palette().color(QPalette::Midlight), 1));
        const QRectF marker = QRectF(rect()).adjusted(3, 3, -3, -3);
        if (isChecked() || underMouse() || hasFocus()) {
            auto highlight = palette().color(QPalette::Highlight);
            painter.setPen(highlight);
            if (isChecked()) painter.setBrush(highlight);
        }
        painter.drawRoundedRect(marker, 2, 2);
    }

  private:
    Qt::KeyboardModifiers modifiers = Qt::NoModifier;
};
} // namespace Unbound
