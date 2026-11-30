// SPDX-License-Identifier: MIT
#pragma once
#include <QMouseEvent>
namespace OpenGateTest {
template<class Check> void tabPointerChecks(Check check) {
    using namespace Unbound;
    for(int count:{2,3,6}) {
        QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.resize(1600,300);
        QHash<QString,QWidget *> leaves;QJsonArray children;
        for(int i=0;i<count;++i) {
            const auto id=QString::number(i);auto leaf=new QWidget(&host);
            leaf->setProperty("groupPanel",id);leaves[id]=leaf;children.append(QJsonObject{{"panel",id}});
        }
        PanelLayoutCallbacks callbacks;callbacks.leaf=[&](const QString &id){return leaves.value(id);};
        callbacks.title=[](const QString &id){return id=="0"?QString("Program Monitor"):id=="1"?QString("Source Monitor"):QString("Panel ")+id;};
        auto tabs=qobject_cast<QTabWidget *>(buildPanelLayoutSurface({{"orientation","tabs"},{"children",children}},&host,&host,callbacks));
        auto layout=new QVBoxLayout(&host);layout->addWidget(tabs);host.show();QApplication::processEvents();
        auto bar=tabs->tabBar();
        auto drag=[&](int from,int to) {
            const QPoint begin=bar->tabRect(from).center(),end=bar->tabRect(to).center();
            QMouseEvent press(QEvent::MouseButtonPress,begin,bar->mapToGlobal(begin),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(bar,&press);
            // A single coalesced pointer event must cross every intermediate tab.
            QMouseEvent move(QEvent::MouseMove,end,bar->mapToGlobal(end),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(bar,&move);
            QMouseEvent release(QEvent::MouseButtonRelease,end,bar->mapToGlobal(end),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(bar,&release);QApplication::processEvents();
        };
        const auto first=tabs->widget(0);drag(0,count-1);
        check(tabs->widget(count-1)==first,"pointer reorder moves first tab to last for N tabs");
        drag(count-1,0);check(tabs->widget(0)==first,"pointer reorder moves last tab to first for N tabs");
        check(tabs->currentWidget()==first,"pointer reorder preserves dragged content identity");
        if(count>2) {
            const auto middle=tabs->widget(count/2);drag(count/2,0);
            check(tabs->widget(0)==middle,"middle tab can be grabbed and moved left");
            drag(0,count-1);
            check(tabs->widget(count-1)==middle,"same tab can immediately be grabbed and moved right");
            drag(count-1,count/2);
            check(tabs->widget(count/2)==middle,"tab can be inserted between existing tabs");
        }
    }
}
}
