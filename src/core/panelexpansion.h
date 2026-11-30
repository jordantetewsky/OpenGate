// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QApplication>
#include <QWidget>
#include "../platform/nativewindowcontract.h"
namespace Unbound {
class PanelExpansion : public QObject
{
public:
    PanelExpansion() { qApp->installEventFilter(this); }
    ~PanelExpansion() override { restore(); if (qApp) qApp->removeEventFilter(this); }
    void abandonForQuit() { current=nullptr; if(qApp)qApp->removeEventFilter(this); }
    void foreground(QWidget *host,bool activate=true)
    {
        restore(); current = host;
        if (!current) return;
        current->setProperty("unboundExpanded", true);
        if(current->isWindow())setNativeExpansionPriority(current, true);
        if(activate){current->raise();if(current->isWindow())current->activateWindow();}
    }
    void restore()
    {
        if (current) {
            if(current->isWindow())setNativeExpansionPriority(current, false);
            current->setProperty("unboundExpanded", false);
        }
        current = nullptr;
    }
protected:
    bool eventFilter(QObject *, QEvent *event) override
    {
        if (current && current->isWindow() && event->type() == QEvent::ApplicationStateChange)
            setNativeExpansionPriority(current, QGuiApplication::applicationState() == Qt::ApplicationActive);
        return false;
    }
private:
    QPointer<QWidget> current;
};
}
