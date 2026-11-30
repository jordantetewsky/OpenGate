// SPDX-License-Identifier: MIT
#pragma once
#include <QMouseEvent>
#include <QTabBar>
#include <QTabWidget>
namespace Unbound {
// Feed coalesced pointer movement through Qt's existing movable-tab behavior.
// Qt 5 hit-tests the moving tab's leading edge: skipping beyond the last tab
// in one event otherwise misses every insertion point and snaps back on release.
class PanelTabBar : public QTabBar {
public:
    explicit PanelTabBar(QWidget *parent):QTabBar(parent) {}
protected:
    void mousePressEvent(QMouseEvent *event) override {
        previous=event->pos();tracking=event->button()==Qt::LeftButton && tabAt(previous)>=0;
        QTabBar::mousePressEvent(event);
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if(tracking && isMovable() && event->buttons()==Qt::LeftButton) {
            int step=32;
            for(int i=0;i<count();++i)if(isTabVisible(i))step=qMin(step,qMax(1,tabRect(i).width()/4));
            const auto start=previous,delta=event->pos()-start;
            const int samples=qMax(1,(qAbs(delta.x())+step-1)/step);
            for(int i=1;i<samples;++i) {
                const QPoint point=start+QPoint(delta.x()*i/samples,delta.y()*i/samples);
                QMouseEvent sample(QEvent::MouseMove,point,mapToGlobal(point),Qt::NoButton,event->buttons(),event->modifiers());
                QTabBar::mouseMoveEvent(&sample);
            }
        }
        previous=event->pos();QTabBar::mouseMoveEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        tracking=false;QTabBar::mouseReleaseEvent(event);
    }
private:
    QPoint previous;
    bool tracking=false;
};
class PanelTabWidget : public QTabWidget {
public:
    explicit PanelTabWidget(QWidget *parent):QTabWidget(parent){setTabBar(new PanelTabBar(this));}
};
}
