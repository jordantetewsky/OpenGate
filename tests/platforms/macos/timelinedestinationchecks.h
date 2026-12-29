// SPDX-License-Identifier: MIT
#pragma once
#include "timelinestackfixture.h"
#include "../../../src/platforms/macos/nativetimelinedestination.h"
#include <QPushButton>
#include <QTemporaryDir>
#include <QShortcutEvent>
#include <cassert>

namespace OpenGateTimelineTest {
inline void checkTimelineDestination() {
    using Role=TimelinePlayhead::Role;
    struct Access : TestTabs {
        QWidget *source=nullptr;
        mutable QList<QUuid> activated;
        std::optional<Role> role(QWidget *pane) const override {
            if(pane==source)return Role::Source;
            return pane==programPane?Role::Program:Role::Parked;
        }
        bool activate(QTabBar *bar,int index,const QUuid &id) const override {
            assert(sequence(tabObject(bar,index))==id);
            activated.append(id);
            return true;
        }
    } access;
    QTemporaryDir dir;
    QSplitter root(Qt::Vertical);
    root.setAttribute(Qt::WA_DontShowOnScreen);
    root.resize(1200,800);
    Pane a(root,QUuid::createUuid()),b(root,QUuid::createUuid()),c(root,QUuid::createUuid());
    for(auto *pane:{&a,&b,&c}) {
        auto *tab=new QObject(&pane->bar);
        tab->setProperty("id",pane->uid);
        pane->bar.setTabData(0,QVariant::fromValue(tab));
    }
    root.show();
    QApplication::processEvents();
    TimelineStackLayout layout([&](QWidget *pane){return access.identity(pane);},dir.path());
    layout.attach(&root,access.projectId);
    NativeTimelineDestination destination(layout,access);
    access.source=&c;
    access.programPane=&a;
    destination.reconcile();
    access.programPane=&b;
    destination.reconcile();
    assert(access.activated.isEmpty());
    const auto replaced=b.uid;
    b.uid=QUuid::createUuid();
    access.tabObject(&b.bar,0)->setProperty("id",b.uid);
    destination.reconcile();
    assert(access.activated.isEmpty());
    b.uid=replaced;
    access.tabObject(&b.bar,0)->setProperty("id",b.uid);
    destination.reconcile();
    QAction insert(&root);
    insert.setObjectName("editInsertOverwriteActionInsert");
    QShortcutEvent shortcut(QKeySequence(Qt::Key_F9),1);
    assert(!destination.requestDestination(&insert,&shortcut));
    destination.transferred(a.uid);
    destination.reconcile();
    assert(access.activated==QList<QUuid>{a.uid});
    access.activated.clear();
    destination.transferred(c.uid);
    destination.reconcile();
    assert(access.activated.isEmpty());
    b.setParent(nullptr);
    access.programPane=nullptr;
    destination.reconcile();
    destination.reconcile();
    assert(access.activated==QList<QUuid>{a.uid});
    access.programPane=&a;
    destination.reconcile();
    a.uid={};
    a.bar.setTabData(0,{});
    access.programPane=nullptr;
    auto *select=new QPushButton("Select Timeline",&a.bar);
    a.bar.setTabButton(0,QTabBar::RightSide,select);
    int requests=0;
    QObject::connect(select,&QPushButton::clicked,[&]{++requests;});
    QApplication::processEvents();
    destination.reconcile();
    assert(destination.requestDestination(&insert,&shortcut));
    QApplication::processEvents();
    assert(requests==1 && access.activated.size()==1);
    access.projectId=QUuid::createUuid();
    assert(!destination.requestDestination(&insert,&shortcut));
}
}
