// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QPainter>
#include <QSplitter>
#include <QTimer>
#include "diagnostics.h"
#include "latencystats.h"
#include "panelresizeparticipant.h"
#include <QPointer>

namespace Unbound {
// Keep the first movement immediate and collapse only excess input between
// updates. Qt still performs the native opaque resize and minimum-size clamping.
class PanelDivider : public QSplitterHandle {
public:
    PanelDivider(Qt::Orientation orientation,QSplitter *parent):QSplitterHandle(orientation,parent) {
        timer.setSingleShot(true);
        timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,[this]{applyPending();});
    }
    ~PanelDivider() override {finishResize();}
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(),QColor("#25262a"));
        const QColor line=underMouse() || dragging?QColor("#747980"):QColor("#4b4e54");
        if(orientation()==Qt::Horizontal)painter.fillRect(width()/2,0,1,height(),line);
        else painter.fillRect(0,height()/2,width(),1,line);
    }
    void enterEvent(QEvent *event) override {QSplitterHandle::enterEvent(event);update();}
    void leaveEvent(QEvent *event) override {QSplitterHandle::leaveEvent(event);update();}
    void mousePressEvent(QMouseEvent *event) override {
        QSplitterHandle::mousePressEvent(event);
        if(event->button()!=Qt::LeftButton)return;
        for(auto *panel:splitter()->findChildren<QWidget *>()) {
            if(auto *participant=dynamic_cast<PanelResizeParticipant *>(panel)) {
                participants.append(panel);
                participant->dividerResize(true);
            }
        }
        dragging=true;pending=false;received=0;resizeTimes.clear();waitTimes.clear();lastUpdate.invalidate();clock.start();update();
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if(!dragging || !opaqueResize() || !event->buttons().testFlag(Qt::LeftButton)){QSplitterHandle::mouseMoveEvent(event);return;}
        ++received;
        globalPoint=event->globalPos();modifiers=event->modifiers();arrival=clock.nsecsElapsed();pending=true;
        if(!lastUpdate.isValid() || lastUpdate.elapsed()>=8)applyPending();
        else if(!timer.isActive())timer.start(qMax(1,8-int(lastUpdate.elapsed())));
        event->accept();
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if(dragging && event->button()==Qt::LeftButton){
            applyPending();finishResize();dragging=false;update();
            logEvent("workspace.divider.timing",{{"input_moves",received},{"resize",resizeTimes.summary()},
                {"input_wait",waitTimes.summary()},{"orientation",int(orientation())},
                {"scope","CPU splitter resize and input scheduling"}});
        }
        QSplitterHandle::mouseReleaseEvent(event);
    }
    bool event(QEvent *event) override {
        if(event->type()==QEvent::UngrabMouse && dragging){applyPending();finishResize();dragging=false;update();}
        return QSplitterHandle::event(event);
    }
private:
    QList<QPointer<QWidget>> participants;
    void finishResize() {
        for(const auto &panel:participants)
            if(auto *participant=dynamic_cast<PanelResizeParticipant *>(panel.data()))
                participant->dividerResize(false);
        participants.clear();
    }
    void applyPending(){
        timer.stop();if(!pending)return;pending=false;
        waitTimes.add(clock.nsecsElapsed()-arrival);
        QMouseEvent move(QEvent::MouseMove,mapFromGlobal(globalPoint),globalPoint,Qt::NoButton,Qt::LeftButton,modifiers);
        QElapsedTimer work;work.start();lastUpdate.start();
        QSplitterHandle::mouseMoveEvent(&move);
        resizeTimes.add(work.nsecsElapsed());
    }
    QTimer timer;
    QElapsedTimer clock,lastUpdate;
    LatencyStats resizeTimes,waitTimes;
    QPoint globalPoint;
    Qt::KeyboardModifiers modifiers=Qt::NoModifier;
    qint64 arrival=0;
    int received=0;
    bool dragging=false,pending=false;
};
class PanelSplitter : public QSplitter {
public:
    using QSplitter::QSplitter;
protected:
    QSplitterHandle *createHandle() override {return new PanelDivider(orientation(),this);}
};
}
