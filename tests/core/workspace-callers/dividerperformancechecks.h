// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QScreen>
#include <QSplitter>
#include <QVBoxLayout>
#include <QThread>
#include "../../../src/core/paneldivider.h"
namespace OpenGateTest {
template<class Check>
void dividerPerformanceChecks(Check check) {
    struct Result {int updates=0;QList<int> sizes;qint64 cpuNs=0;bool live=false;bool tracked=true; qint64 maxSettleMs=0;};
    auto measure=[](bool optimized,bool paced){
        QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.resize(1000,600);
        // Give the test window an explicit position before mapping the press.
        // Otherwise macOS can center it after the first mouse event.
        if(auto *screen=QGuiApplication::primaryScreen())
            host.move(screen->availableGeometry().topLeft()+QPoint(40,40));
        auto layout=new QVBoxLayout(&host);
        QSplitter *split=optimized?static_cast<QSplitter *>(new Unbound::PanelSplitter(Qt::Horizontal,&host)):new QSplitter(Qt::Horizontal,&host);
        split->setHandleWidth(6);split->setOpaqueResize(true);split->setChildrenCollapsible(false);layout->addWidget(split);
        for(int side=0;side<2;++side){
            auto column=new QSplitter(Qt::Vertical,split);
            for(int row=0;row<4;++row){auto content=new QWidget(column);content->setMinimumSize(40,30);column->addWidget(content);}
            split->addWidget(column);
        }
        host.show();QApplication::processEvents();split->setSizes({450,450});QApplication::processEvents();
        Result result;QObject::connect(split,&QSplitter::splitterMoved,&host,[&]{++result.updates;});
        auto handle=split->handle(1);auto origin=handle->mapToGlobal(handle->rect().center());const auto before=split->sizes();
        auto send=[&](QEvent::Type type,int offset){
            const auto p=origin+QPoint(offset,0);
            QMouseEvent e(type,handle->mapFromGlobal(p),p,type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(handle,&e);
        };
        QElapsedTimer elapsed;elapsed.start();send(QEvent::MouseButtonPress,0);
        for(int i=1;i<=120;++i){
            send(QEvent::MouseMove,i);
            if(paced && i%10==0){
                QElapsedTimer turn;turn.start();
                const auto tracking=[&]{return qAbs(split->sizes().first()-before.first()-i)<=1;};
                // Allow a busy test host to deliver a precise timer late. The
                // measured settle interval remains visible in the report.
                while(turn.elapsed()<12 || (!tracking() && turn.elapsed()<100)){
                    QApplication::processEvents();QThread::msleep(1);
                }
                result.tracked &= tracking();
                result.maxSettleMs=qMax(result.maxSettleMs,turn.elapsed());
            }
        }
        result.live=split->sizes()!=before;
        send(QEvent::MouseButtonRelease,120);result.cpuNs=elapsed.nsecsElapsed();result.sizes=split->sizes();return result;
    };
    const auto baseline=measure(false,false),optimized=measure(true,false);
    check(optimized.live,"divider starts resizing before release");
    check(optimized.sizes==baseline.sizes,"coalesced divider reaches exactly the native final position");
    check(optimized.updates<baseline.updates,"burst input causes fewer nested geometry updates");
    const auto pacedBaseline=measure(false,true),pacedOptimized=measure(true,true);
    check(pacedBaseline.tracked && pacedOptimized.tracked && pacedOptimized.sizes==pacedBaseline.sizes,"paced input tracks each settled position while the divider remains held");
    std::printf("Divider paced: baseline %d updates (settle max %lld ms); coalesced %d updates (settle max %lld ms)\n",pacedBaseline.updates,static_cast<long long>(pacedBaseline.maxSettleMs),pacedOptimized.updates,static_cast<long long>(pacedOptimized.maxSettleMs));
    std::printf("Divider burst: baseline %d updates %.3f ms; coalesced %d updates %.3f ms\n",baseline.updates,baseline.cpuNs/1e6,optimized.updates,optimized.cpuNs/1e6);
}
}
