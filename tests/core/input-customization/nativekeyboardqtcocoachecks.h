// SPDX-License-Identifier: MIT
#pragma once
#include <QMenuBar>
#include <QMenu>
#include "../../../src/core/nativekeyboardentryroute.h"

namespace OpenGateTest {
inline QList<NSMenuItem *> qtKeyboardItems(NSMenu *menu,bool visibleOnly=false) {
    QList<NSMenuItem *> result;
    for(NSMenuItem *item in menu.itemArray) {
        if(visibleOnly && item.hidden)continue;
        if([item.title isEqualToString:@"Keyboard Customization…"])result.append(item);
        if(item.submenu)result.append(qtKeyboardItems(item.submenu,visibleOnly));
    }
    return result;
}
template<class Check,class Settle> void nativeKeyboardQtCocoaChecks(Check check,Settle settle) {
    QMenuBar bar;bar.setNativeMenuBar(true);
    auto menu=bar.addMenu("Fixture");
    auto original=new QAction(QString::fromUtf8("Keyboard Customization…"),menu);
    original->setMenuRole(QAction::ApplicationSpecificRole);
    menu->addAction(original);
    settle();
    auto matches=qtKeyboardItems(NSApp.mainMenu,true);
    check(matches.size()==1,"Qt Cocoa creates the real merged application-menu item");
    if(matches.size()!=1)return;
    NSMenuItem *item=matches.front();
    check([NSStringFromClass([item class]) isEqualToString:@"QCocoaNSMenuItem"],"fixture uses Resolve's real Qt Cocoa menu item");
    int nativeCalls=0,opened=0;bool available=true;
    QObject::connect(original,&QAction::triggered,[&]{++nativeCalls;});
    const auto associations=original->associatedWidgets();
    QObject owner;
    auto route=new Unbound::NativeKeyboardEntryRoute(&owner);
    route->openPanel=[&]{if(!available)return false;++opened;return true;};
    settle();
    check(item.target!=nil,"real Qt merged item receives the AppKit lease");
    original->setEnabled(false);original->setEnabled(true);
    settle();
    check(item.target!=nil,"lease survives actual Qt QAction synchronization without another tracking begin");
    [item.menu performActionForItemAtIndex:[item.menu indexOfItem:item]];settle();
    check(opened==1 && nativeCalls==0,"actual AppKit menu dispatch opens retained route after Qt synchronization");
    route->openPanel=[&]{
        original->setShortcut(QKeySequence("Alt+Shift+L"));
        route->refresh(); // opening a window may itself refresh the menubar
        ++opened;return true;
    };
    [item.menu performActionForItemAtIndex:[item.menu indexOfItem:item]];settle();
    check(opened==2 && nativeCalls==0,"selected item survives menubar synchronization during the opener");
    delete route;

    // Qt keeps merged application-menu items as hidden rows after destruction.
    auto temporary=new QAction(QString::fromUtf8("Keyboard Customization…"),menu);
    temporary->setMenuRole(QAction::ApplicationSpecificRole);menu->addAction(temporary);settle();
    delete temporary;settle();
    matches=qtKeyboardItems(NSApp.mainMenu);
    bool hiddenOrphan=false;for(auto candidate:matches)if(candidate.hidden)hiddenOrphan=true;
    check(hiddenOrphan,"Qt leaves a hidden same-title merged orphan after action deletion");
    route=new Unbound::NativeKeyboardEntryRoute(&owner);
    route->openPanel=[&]{if(!available)return false;++opened;return true;};settle();
    check(item.target!=nil,"hidden Qt orphan does not prevent leasing the visible native entry");
    const int beforeOpened=opened,beforeNative=nativeCalls;
    [item.menu performActionForItemAtIndex:[item.menu indexOfItem:item]];settle();
    check(opened==beforeOpened+1 && nativeCalls==beforeNative,"visible merged entry invokes retained editor despite hidden orphan");
    available=false;
    [item.menu performActionForItemAtIndex:[item.menu indexOfItem:item]];settle();
    check(nativeCalls==beforeNative+1,"real Qt merged entry preserves native fallback exactly once");
    delete route;
    check(item.target==nil && item.action==NSSelectorFromString(@"qt_itemFired:"),"real Qt responder target/action restore on teardown");
    check(original->associatedWidgets()==associations,"real Qt native action associations remain unchanged");
    original->trigger();check(nativeCalls==beforeNative+2,"real Qt native action connections survive routing");
}
}
