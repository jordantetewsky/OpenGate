// SPDX-License-Identifier: MIT
#pragma once
#include <QKeyEvent>
#include <QKeySequence>
#include <QPushButton>
#include <functional>

namespace Unbound {
// Capture one physical key, including a bare modifier. Escape cancels capture.
class TrackpadDragKey : public QPushButton {
public:
    explicit TrackpadDragKey(QWidget *parent) : QPushButton(parent) {
        setObjectName("trackpadVerticalDragKey");
        connect(this,&QPushButton::clicked,this,[this] {
            recording=true;
            setFocus();
            setText(tr("Press a key"));
        });
    }
    void setKey(int next) {
        recording=false;
        key=next;
        switch (key) {
        case Qt::Key_Shift: setText(tr("Shift")); break;
        case Qt::Key_Control: setText(tr("Command")); break;
        case Qt::Key_Meta: setText(tr("Control")); break;
        case Qt::Key_Alt: setText(tr("Option")); break;
        default: setText(QKeySequence(key).toString(QKeySequence::NativeText)); break;
        }
    }
    std::function<void(int)> changed;
protected:
    bool event(QEvent *event) override {
        if (recording && event->type()==QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        if (recording && event->type()==QEvent::KeyPress) {
            const auto next=static_cast<QKeyEvent *>(event)->key();
            if (next==Qt::Key_Escape) setKey(key);
            else if (next>0 && next<Qt::Key_unknown) {
                setKey(next);
                if (changed) changed(key);
            }
            return true;
        }
        if (recording && event->type()==QEvent::FocusOut) setKey(key);
        return QPushButton::event(event);
    }
private:
    bool recording=false;
    int key=Qt::Key_Shift;
};
}
