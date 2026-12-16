// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QApplication>
#include <QPainter>
#include <QKeyEvent>
#include <QMouseEvent>
#include <functional>
#include <optional>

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

    enum class SweepPhase { Begin, Move, End };
    using SweepHandler = std::function<void(QPoint, SweepPhase)>;
    void setSweepHandler(SweepHandler handler) { sweep = std::move(handler); }

    Qt::KeyboardModifiers selectionModifiers() const { return modifiers; }

  protected:
    void mousePressEvent(QMouseEvent *event) override {
        modifiers = event->modifiers();
        if (event->button() == Qt::LeftButton && modifiers == Qt::NoModifier) {
            origin = event->globalPos();
            sweeping = false;
        }
        QAbstractButton::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (origin && sweep && event->buttons().testFlag(Qt::LeftButton)) {
            const auto delta = event->globalPos() - *origin;
            if (!sweeping && qAbs(delta.y()) >= QApplication::startDragDistance()) {
                sweeping = true;
                setDown(false);
                sweep(*origin, SweepPhase::Begin);
            }
            if (sweeping) {
                sweep(event->globalPos(), SweepPhase::Move);
                event->accept();
                return;
            }
        }
        QAbstractButton::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            origin.reset();
            if (sweeping) {
                sweeping = false;
                setDown(false);
                sweep(event->globalPos(), SweepPhase::End);
                event->accept();
                return;
            }
        }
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
    SweepHandler sweep;
    std::optional<QPoint> origin;
    bool sweeping = false;
    Qt::KeyboardModifiers modifiers = Qt::NoModifier;
};
} // namespace Unbound
