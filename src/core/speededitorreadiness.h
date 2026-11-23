// SPDX-License-Identifier: MIT
#pragma once
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVector>
#include <functional>

namespace Unbound {
// Retries transient runtime discovery for a bounded readiness episode. It owns
// scheduling only; the runtime still decides eligibility and publishes mappings.
class SpeedEditorReadiness : public QObject {
public:
    SpeedEditorReadiness(std::function<bool()> needed,std::function<void()> refresh,
            QObject *parent=nullptr,QVector<int> delays={250,500,1000,2000,4000,8000})
        :QObject(parent),needed(std::move(needed)),refresh(std::move(refresh)),delays(std::move(delays)) {
        timer.setSingleShot(true);
        connect(&timer,&QTimer::timeout,this,[this]{attempt();});
    }
    void request() {
        if(stopped || attempting || timer.isActive())return;
        next=0;schedule();
    }
    void stop() {stopped=true;timer.stop();}
private:
    QTimer timer;
    std::function<bool()> needed;
    std::function<void()> refresh;
    QVector<int> delays;
    int next=0;
    bool attempting=false,stopped=false;
    void schedule() {
        if(!stopped && needed && needed() && next<delays.size())timer.start(delays[next++]);
    }
    void attempt() {
        if(stopped || !needed || !needed())return;
        const QPointer<SpeedEditorReadiness> guard(this);
        attempting=true;
        if(refresh)refresh();
        if(!guard)return;
        attempting=false;schedule();
    }
};
}
