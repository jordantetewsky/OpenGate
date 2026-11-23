// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
#include "../../../../src/core/speededitorreadiness.h"

template<class Check> void checkRuntimeReadiness(Check check) {
    using namespace Unbound;
    const auto pump=[] {for(int i=0;i<20;++i)QCoreApplication::processEvents();};
    {
        Fixture f;f.profiles->create("Startup menu delay");f.configure("cam_7");
        // Descriptor discovery succeeds before Resolve creates its menu action.
        f.marker->setObjectName("not-ready");f.profiles->save();
        check(f.runtime->needsRefresh() && f.mappings.isEmpty(),"missing native action remains retryable after catalog is ready");
        int attempts=0;
        SpeedEditorReadiness readiness([&]{return f.runtime->needsRefresh();},[&]{
            ++attempts;if(attempts==2)f.marker->setObjectName("markAddMarker");f.runtime->refresh();
        },nullptr,{0,0,0});
        readiness.request();pump();
        check(attempts==2 && !f.runtime->needsRefresh() && f.mappings.size()==1,
            "startup action becomes mapped without opening customization or another native Show event");
        f.press(7);f.runtime->drain();check(f.markerCalls==1,"automatically recovered mapping delivers committed command");
    }
    {
        Fixture f;f.profiles->create("Startup command-tree delay");f.configure("cam_7");
        f.pendingIds.insert("savedMarkerAlias");f.profiles->save();
        check(f.runtime->needsRefresh() && f.mappings.isEmpty(),"incomplete ready catalog retains automatic startup recovery");
        int attempts=0;
        SpeedEditorReadiness readiness([&]{return f.runtime->needsRefresh();},[&]{
            ++attempts;if(attempts==2)f.pendingIds.clear();f.runtime->refresh();
        },nullptr,{0,0,0});
        readiness.request();pump();f.press(7);f.runtime->drain();
        check(attempts==2 && !f.runtime->needsRefresh() && f.markerCalls==1,
            "late command identity activates and executes without editor, profile switch or manual refresh");
    }
    {
        int attempts=0;bool needed=true;SpeedEditorReadiness *current=nullptr;
        SpeedEditorReadiness readiness([&]{return needed;},[&]{++attempts;current->request();},nullptr,{0,0,0});
        current=&readiness;readiness.request();pump();
        check(attempts==3,"reentrant runtime notification does not restart exhausted retry budget");
        readiness.request();pump();check(attempts==6,"later readiness event starts a fresh bounded episode");
        readiness.request();needed=false;pump();check(attempts==6,"successful discovery cancels scheduled retry work");
        needed=true;readiness.request();readiness.stop();pump();check(attempts==6,"shutdown retires scheduled retries");
    }
}
