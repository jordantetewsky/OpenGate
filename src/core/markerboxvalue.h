// SPDX-License-Identifier: MIT
#pragma once
#include <QEvent>
#include <QLineEdit>
#include <QStyleOptionFrame>

namespace Unbound {
// Keep the original value available for editing and tooltips. A read-only
// line edit normally scrolls to the cursor and hides the start of a timecode.
class MarkerBoxValue final : public QLineEdit {
public:
    explicit MarkerBoxValue(QWidget *parent,Qt::TextElideMode mode):QLineEdit(parent),mode(mode) {}
    void display(const QString &value) {
        full=value;
        setToolTip(value);
        fit();
    }
    void editable(bool active) {
        setReadOnly(!active);
        if(active) {
            if(text()!=full)setText(full);
        } else {
            full=text();
            fit();
        }
    }
protected:
    void resizeEvent(QResizeEvent *event) override {
        QLineEdit::resizeEvent(event);
        fit();
    }
    void changeEvent(QEvent *event) override {
        QLineEdit::changeEvent(event);
        if(event->type()==QEvent::FontChange || event->type()==QEvent::StyleChange)fit();
    }
private:
    QString full;
    Qt::TextElideMode mode;
    void fit() {
        if(!isReadOnly() || width()<=0)return;
        QStyleOptionFrame option;
        initStyleOption(&option);
        const auto area=style()->subElementRect(QStyle::SE_LineEditContents,&option,this);
        const int available=qMax(0,area.width()-textMargins().left()-textMargins().right()-4);
        const auto label=fontMetrics().elidedText(full,mode,available);
        if(text()!=label)setText(label);
        setCursorPosition(0);
    }
};
}
