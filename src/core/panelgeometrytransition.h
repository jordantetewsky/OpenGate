// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include <QPointer>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <functional>
namespace Unbound {
// Presentation only: interpolate an existing host's geometry. Never own panel
// placement, reparent content, persist intermediate frames or queue user input.
class PanelGeometryTransition : public QObject {
public:
    explicit PanelGeometryTransition(QObject *owner):QObject(owner) {
        animation.setDuration(120);animation.setEasingCurve(QEasingCurve::OutCubic);
        connect(&animation,&QVariantAnimation::valueChanged,this,[this](const QVariant &value){
            if(!window || !active())return;
            const auto frame=value.toRect();if(window->geometry()==frame)return;
            QElapsedTimer cost;cost.start();window->setGeometry(frame);
            // A costly native resize must not produce a sequence of slow frames.
            if(cost.nsecsElapsed()>12000000 && active()) {
                const auto token=generation;animation.stop();
                QTimer::singleShot(0,this,[this,token]{if(token==generation)finish();});
            }
        });
        connect(&animation,&QVariantAnimation::finished,this,[this]{complete();});
    }
    bool active() const {return animation.state()==QAbstractAnimation::Running;}
    QRect destination() const {return target;}
    void start(QWidget *host,const QRect &bounds,std::function<void()> done={},bool animated=true) {
        cancel();window=host;target=bounds;completion=std::move(done);
        if(!window || !bounds.isValid()){complete();return;}
        if(!animated || !window->isVisible() || window->geometry()==bounds){finish();return;}
        animation.setStartValue(window->geometry());animation.setEndValue(bounds);animation.start();
    }
    void cancel() {++generation;animation.stop();completion={};window=nullptr;target={};}
    void finish() {
        animation.stop();if(window && target.isValid())window->setGeometry(target);complete();
    }
private:
    void complete(){auto callback=std::move(completion);window=nullptr;target={};if(callback)callback();}
    QVariantAnimation animation;
    QPointer<QWidget> window;
    QRect target;
    std::function<void()> completion;
    unsigned generation=0;
};
}
