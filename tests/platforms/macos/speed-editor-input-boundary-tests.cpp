// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorinputboundary.h"
#include "../../core/input-customization/report-filter/checks.h"
#include <QLineEdit>
#include <QMenu>
#include <QVBoxLayout>

int main(int argc,char **argv) {
    QApplication app(argc,argv);using namespace ReportFilterTests;
    Filter filter;filter.connect(1);filter.publish({{4,40,Filter::Role::Actions,true}});
    send(filter,buttons());int boundaries=0;std::function<void()> duringCancel;
    Unbound::SpeedEditorInputBoundary watcher(&app,[&]{
        ++boundaries;filter.invalidateInput();const auto nested=duringCancel;if(nested)nested();},
        [](QObject *object){return object->objectName().startsWith("WStackPage_");});
    QWidget window;window.setAttribute(Qt::WA_DontShowOnScreen);
    QVBoxLayout layout(&window);QLineEdit first,second;layout.addWidget(&first);layout.addWidget(&second);
    window.show();QApplication::setActiveWindow(&window);first.setFocus();QApplication::processEvents();
    auto press=send(filter,buttons({4})).events[0];const auto before=boundaries;
    second.setFocus();first.setFocus();
    check(boundaries>before && !filter.current(press),
        "real Qt focus round trip retires raw press synchronously without polling");
    check(send(filter,wheel()).eventCount==0,"focus round trip quarantines held wheel through physical release");
    send(filter,buttons());press=send(filter,buttons({4})).events[0];
    QEvent deactivate(QEvent::ApplicationDeactivate),activate(QEvent::ApplicationActivate);
    QApplication::sendEvent(&app,&deactivate);QApplication::sendEvent(&app,&activate);
    check(!filter.current(press),"application leave and return before poll cannot resurrect input");
    send(filter,buttons());press=send(filter,buttons({4})).events[0];
    QWidget page;page.setObjectName("WStackPage_Edit");QEvent show(QEvent::Show),hide(QEvent::Hide);
    QApplication::sendEvent(&page,&hide);QApplication::sendEvent(&page,&show);
    check(!filter.current(press),"native page hide/show invalidates queued input with unchanged focus");
    send(filter,buttons());press=send(filter,buttons({4})).events[0];
    QDialog dialog;QApplication::sendEvent(&dialog,&show);QApplication::sendEvent(&dialog,&hide);
    check(!filter.current(press),"dialog open/close retires input before a polling round trip");
    send(filter,buttons());press=send(filter,buttons({4})).events[0];
    QMenu popup;QApplication::sendEvent(&popup,&show);QApplication::sendEvent(&popup,&hide);
    check(!filter.current(press),"popup open/close also establishes an input boundary");
    send(filter,buttons());press=send(filter,buttons({4})).events[0];
    QWidget decoration;QApplication::sendEvent(&decoration,&show);QApplication::sendEvent(&decoration,&hide);
    check(filter.current(press),"ordinary decoration visibility does not cancel held assignments");
    duringCancel=[&]{
        duringCancel={};send(filter,buttons());press=send(filter,buttons({4})).events[0];
        QApplication::sendEvent(&app,&activate);
    };
    QApplication::sendEvent(&app,&deactivate);
    check(!filter.current(press),"nested focus boundary retires input arriving during native cancellation");
    QObject lifetime;Unbound::SpeedEditorInputBoundary *destroyed=nullptr;
    destroyed=new Unbound::SpeedEditorInputBoundary(&lifetime,[&]{delete destroyed;destroyed=nullptr;});
    QApplication::sendEvent(&app,&deactivate);
    check(!destroyed,"coordinator destruction during cancellation does not access dead watcher");
    std::printf("speed editor input boundaries: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
