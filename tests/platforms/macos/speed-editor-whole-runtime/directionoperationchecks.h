// SPDX-License-Identifier: MIT
#pragma once
#include "continuouschecks.h"

template<class Check> void checkIndependentContinuousDirections(Check check) {
    using namespace Unbound;
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());
        f.profiles->create("Modal opened by custom Hold");f.clear("cam_1");
        f.assign("cam_1","hold","holdAction");f.assign("cam_1","hold_right","speed-editor.native.move");f.profiles->save();
        QObject::connect(f.actions["holdAction"],&QAction::triggered,[&]{f.block="modal-dialog";});
        f.report(WholeFixture::buttons({51}));f.drain();
        f.detectors.last()->deliver("hold");f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["holdAction"]==1 && operation.begins.isEmpty() && operation.updates.isEmpty(),
            "custom Hold opening modal without context change prevents following queued native begin and update");
        f.block.clear();f.drain();
        check(operation.begins.isEmpty() && operation.updates.isEmpty(),"closing modal cannot replay blocked native wheel movement");
        f.report(WholeFixture::buttons({}));f.drain();
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());
        f.profiles->create("Blocked no-action direction");f.clear("cam_1");
        f.assign("cam_1","hold_left","speed-editor.native.move");
        f.profiles->assign("cam_1","hold_right",{{"disabled",true}});f.profiles->save();
        f.report(WholeFixture::buttons({51}));f.drain();f.report(WholeFixture::wheel(-512));f.drain();
        f.report(WholeFixture::wheel(512));f.block="modal-dialog";f.drain();
        check(!operation.active && operation.ends==1 && operation.updates==QList<qint32>{-512},
            "modal blocking a no-action direction still ends the preceding native transaction without applying its queued delta");
        f.block.clear();f.drain();
        check(operation.begins.size()==1 && !operation.active,"unblocking does not revive discarded no-action boundary or prior native transaction");
        f.report(WholeFixture::buttons({}));f.drain();
    }
    for(const auto &id:ContinuousFixture::operations()) {
        ContinuousFixture operation;WholeFixture f(true,operation.port());
        f.profiles->create("Independent continuous directions");f.clear("cam_1");
        f.assign("cam_1","hold_left",id);f.assign("cam_1","hold_right","zoomIn");f.profiles->save();
        check(f.mappings.size()==1,"one continuous dial direction and independent ordinary direction are admitted");
        f.report(WholeFixture::buttons({51}));f.drain();
        f.report(WholeFixture::wheel(-512));f.drain();
        check(operation.begins==QStringList{id} && operation.updates==QList<qint32>{-512},
            "independent continuous direction preserves relative native motion");
        f.report(WholeFixture::wheel(512));f.drain();
        check(!operation.active && operation.ends==1 && !f.calls["zoomIn"],
            "sub-step ordinary direction ends continuous transaction before any command step");
        f.report(WholeFixture::wheel(512));f.drain();
        check(f.calls["zoomIn"]==1,"ordinary direction accumulates its own native-scaled step after handoff");
        f.report(WholeFixture::wheel(-512));f.drain();
        f.report(WholeFixture::wheel(512));f.drain();
        check(f.calls["zoomIn"]==1 && operation.ends==2,
            "continuous motion discards prior ordinary fractional remainder before returning to ordinary direction");
        f.report(WholeFixture::buttons({}));f.drain();
        f.profiles->assign("cam_1","hold_right",{{"disabled",true}});f.profiles->save();
        f.report(WholeFixture::buttons({51}));f.drain();
        f.report(WholeFixture::wheel(-512));f.drain();f.report(WholeFixture::wheel(512));f.drain();
        check(!operation.active && operation.ends==3 && f.calls["zoomIn"]==1,
            "disabled sibling direction finishes continuous transaction without any ordinary action");
        f.report(WholeFixture::buttons({}));f.drain();
    }
    for(const bool mode:{false,true}) {
        ContinuousFixture operation;WholeFixture f(true,operation.port());
        f.profiles->create("Different continuous direction functions");f.clear("cam_1",mode?"mode":"actions");
        f.assign("cam_1",mode?"left":"hold_left","speed-editor.native.roll");
        f.assign("cam_1",mode?"right":"hold_right","speed-editor.native.move");f.profiles->save();
        f.report(WholeFixture::buttons({51}));if(mode)f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(-512));f.drain();
        operation.incompleteEnd=true;f.report(WholeFixture::wheel(512));f.drain();
        check(operation.begins==QStringList{"speed-editor.native.roll"} && operation.updates==QList<qint32>{-512},
            "opposite continuous function cannot begin while original transaction release is pending");
        operation.incompleteEnd=false;f.drain();f.report(WholeFixture::wheel(512));f.drain();
        check(operation.begins==QStringList{"speed-editor.native.roll","speed-editor.native.move"} &&
              operation.updates==QList<qint32>{-512,512},
            "fresh opposite motion starts its own function after pending native cleanup finishes");
        if(mode){f.report(WholeFixture::buttons({29}));f.report(WholeFixture::buttons({}));}
        else f.report(WholeFixture::buttons({}));
        f.drain();check(!operation.active,"native mode exit or physical release ends independently assigned direction function");
    }
}
