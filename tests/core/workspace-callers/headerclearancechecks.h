// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/workspaceheaderclearance.h"

namespace OpenGateTest {
template<class Check> void headerClearanceChecks(Check check) {
    QWidget page;page.setAttribute(Qt::WA_DontShowOnScreen);
    auto original=new QHBoxLayout(&page);original->setContentsMargins(3,7,5,9);
    page.show();
    Unbound::WorkspaceHeaderClearance clearance;
    clearance.update(&page,32);
    check(page.layout()==original && original->contentsMargins()==QMargins(3,32,5,9),
          "header clearance changes only the original native layout's top inset");
    for(int i=0;i<20;++i)clearance.update(&page,32);
    check(original->contentsMargins().top()==32,"repeated header refresh never accumulates clearance");
    clearance.update(&page,0);
    check(original->contentsMargins()==QMargins(3,7,5,9),"header removal restores native margins");
    clearance.update(&page,32);
    original->setContentsMargins(11,48,13,15);
    clearance.update(&page,32);clearance.release();
    check(original->contentsMargins()==QMargins(11,48,13,15),"later native layout changes survive clearance release");
    original->setContentsMargins(3,7,5,9);clearance.update(&page,32);
    QWidget parking;parking.setLayout(original);
    auto replacement=new QVBoxLayout(&page);replacement->setContentsMargins(2,4,6,8);
    clearance.update(&page,36);
    check(original->contentsMargins()==QMargins(3,7,5,9) && replacement->contentsMargins()==QMargins(2,36,6,8),
          "layout transition releases the previous layout before reserving the current one");
    page.hide();clearance.update(&page,36);
    check(replacement->contentsMargins()==QMargins(2,4,6,8),"page departure releases header clearance");
}
}
