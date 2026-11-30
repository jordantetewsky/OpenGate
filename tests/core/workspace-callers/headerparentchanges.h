// SPDX-License-Identifier: MIT
#pragma once
#include <QObject>
#include <QWidget>
#include <QSet>
#include <QEvent>
namespace OpenGateTest {
class HeaderParentChanges : public QObject {
public:
    explicit HeaderParentChanges(QWidget *root) {
        for(auto widget:root->findChildren<QWidget *>())if(widget->property("openGateChrome").toBool()) {
            watched.insert(widget);widget->installEventFilter(this);
        }
    }
    int changes=0;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(watched.contains(object) && event->type()==QEvent::ParentChange)++changes;
        return false;
    }
private:
    QSet<QObject *> watched;
};
}
