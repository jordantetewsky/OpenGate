// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsObject>
#include <QGraphicsScene>
#include <QKeyEvent>

namespace UiBin {
class UiBinScene : public QGraphicsScene {
    Q_OBJECT
protected:
    bool event(QEvent *event) override {
        if (event->type() == QEvent::KeyRelease) return true;
        return QGraphicsScene::event(event);
    }
};

// A native inline editor receives scene keys while QWidget focus stays on the view.
class UiBinWidgetEditorItemBase : public QGraphicsObject {
    Q_OBJECT
public:
    QString typed;
    QRectF boundingRect() const override { return {0, 0, 100, 24}; }
    void paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *) override {}
protected:
    void keyPressEvent(QKeyEvent *event) override {
        typed += event->text();
        event->accept();
    }
};
}
