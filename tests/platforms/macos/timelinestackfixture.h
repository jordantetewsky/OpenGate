// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/nativetimelinetabs.h"
#include <QVBoxLayout>
namespace OpenGateTimelineTest {
using namespace Unbound;
struct Pane : QWidget {
    QTabBar bar;
    QGraphicsScene scene;
    QGraphicsView view{&scene};
    QUuid uid;
    Pane(QSplitter &owner,QUuid id):QWidget(&owner),uid(id) {
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(0,0,0,0);
        layout->addWidget(&bar);
        layout->addWidget(&view);
        bar.addTab("Timeline");
        bar.setMovable(true);
        view.setObjectName("m_TiTimelineView");
        owner.addWidget(this);
    }
};
struct TestTabs : NativeTimelineTabAccess {
    QUuid projectId=QUuid::createUuid();
    QUuid sequenceId=QUuid::createUuid();
    mutable QUuid loaded;
    mutable int selections=0;
    mutable int switches=0;
    QWidget *programPane=nullptr;
    bool program(QWidget *pane) const override {return pane==programPane;}
    bool synchronize(QWidget *pane,QTabBar *bar,const QUuid &id,bool alreadyOpen) const override {
        assert(pane==programPane && id==identity(pane));
        ++switches;
        if(alreadyOpen) {
            for(int i=0;i<bar->count();++i)if(sequence(tabObject(bar,i))==id) {
                bar->setCurrentIndex(i);
                return true;
            }
            return false;
        }
        tabObject(bar,bar->currentIndex())->setProperty("id",id);
        return true;
    }
    QUuid project() const override {return projectId;}
    QUuid identity(QWidget *pane) const override {return static_cast<Pane *>(pane)->uid;}
    QString title(QWidget *pane) const override {return pane->property("title").toString();}
    QObject *tabObject(QTabBar *bar,int index) const override {
        return bar->tabData(index).value<QObject *>();
    }
    QUuid sequence(QObject *tab) const override {return tab?tab->property("id").toUuid():QUuid{};}
    QHash<QUuid,int> choices() const override {return {{sequenceId,4}};}
    bool addTab(QTabBar *bar) const override {
        auto *tab=new QObject(bar);
        const int index=bar->addTab("New");
        bar->setTabData(index,QVariant::fromValue(tab));
        bar->setCurrentIndex(index);
        return true;
    }
    bool closeTab(QTabBar *bar,int index,QObject *expected) const override {
        if(!expected || tabObject(bar,index)!=expected)return false;
        bar->tabCloseRequested(index);
        return true;
    }
    bool select(QObject *tab,int index) const override {
        assert(index==4);
        tab->setProperty("id",sequenceId);
        ++selections;
        return true;
    }
    bool loadSource(QObject *tab) const override {
        loaded=sequence(tab);
        return !loaded.isNull();
    }
};
 }
