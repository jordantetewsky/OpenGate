// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cstdio>
#include "../../../src/core/speededitorprofiles.h"
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);QTemporaryDir files;
    Unbound::SpeedEditorProfiles owner(files.filePath("profiles.json"));
    int checks=0,failures=0;QList<QJsonObject> published;
    auto check=[&](bool ok,const char *name){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    owner.committedProfileChanged=[&](const QJsonObject &profile){published.append(profile);};
    check(owner.committedProfile()==Unbound::SpeedEditorProfile::native(),"startup exposes saved native profile without an editor");
    check(owner.create("First").isEmpty() && published.size()==1,"creating/selecting saved profile publishes once");
    const auto first=owner.activeId();
    const QJsonObject command{{"command","viewZoomSubZoomOut"}};
    check(owner.assign("cam_1","press",command).isEmpty() && owner.dirty() && published.size()==1,"arbitrary button draft does not activate hardware mapping");
    check(owner.committedProfile()["controls"].toObject().isEmpty(),"saved snapshot excludes draft");
    check(owner.save().isEmpty() && published.size()==2 && published.last()==owner.committedProfile(),"Save publishes exactly the committed mapping");
    check(owner.save().isEmpty() && published.size()==2,"redundant Save does not publish another generation");
    check(owner.assign("cam_2","press",command).isEmpty() && owner.discard().isEmpty() && published.size()==2,"discarded draft never changes runtime mapping");
    check(owner.create("Second").isEmpty() && published.size()==3,"new selection publishes without native keyboard editor");
    check(owner.select(first).isEmpty() && published.size()==4 && published.last()["controls"].toObject().contains("cam_1"),"switching profiles publishes saved mappings");
    const auto before=published.size();
    check(!owner.select("missing").isEmpty() && published.size()==before,"failed selection cannot activate phantom mapping");
    Unbound::SpeedEditorProfiles stale(files.filePath("profiles.json"));int staleEvents=0;
    stale.committedProfileChanged=[&](const QJsonObject &){++staleEvents;};
    check(owner.rename("Renamed").isEmpty() && !stale.rename("Stale").isEmpty() && staleEvents==0,"failed stale write never publishes");
    bool reentered=false;
    owner.committedProfileChanged=[&](const QJsonObject &profile){
        if(profile["id"]=="native")reentered=owner.select(first).isEmpty();
    };
    check(owner.select("native").isEmpty() && reentered && owner.activeId()==first,"publication runs after releasing the file lock");
    owner.committedProfileChanged={};
    check(owner.remove().isEmpty() && owner.committedProfile()==Unbound::SpeedEditorProfile::native(),"deleting selected profile returns committed state to Native");
    std::printf("committed profile publication: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
