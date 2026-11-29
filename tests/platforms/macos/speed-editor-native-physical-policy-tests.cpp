// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include "speed-editor-wheel-mode-fixture.h"
#include "../../../src/platforms/macos/speededitornativephysicalpolicy.h"
namespace {
using Policy=Unbound::SpeedEditorNativePhysicalPolicy;
using Result=Policy::Result;
using Address=Policy::Address;
int checks=0,failures=0;
void check(bool ok,const char *label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",label);}}
struct Fixture:SpeedEditorWheelModeFixtureSupport::Fixture {
    std::optional<bool> context=false;std::optional<int> replayState=0;unsigned remapped=0;
    int maps=0,contexts=0,predicates=0;
    Fixture():SpeedEditorWheelModeFixtureSupport::Fixture(0x10000,0x20000,::check) {
        put(manager+0xa0,Address(0));put(device+0x80,Address(0));put(0x11df75768ULL,(unsigned char)0);
        put(0x11df75769ULL,(unsigned char)0);put(0x11df7b0d9ULL,(unsigned char)0);
    }
    Policy policy() {
        Policy::Port p;static_cast<Unbound::SpeedEditorNativeDeviceAccess::Port &>(p)=port();
        p.contextSuppressed=[this]{check(!locked,"context TLS read precedes device lock");++contexts;return context;};
        p.remap=[this](std::uint16_t raw){check(!locked,"logical remapper runs outside nonrecursive lock");++maps;return std::uint16_t(remapped?remapped:raw);};
        p.replayTransportState=[this]{check(!locked,"Replay predicate runs outside device lock");++predicates;return replayState;};
        return Policy(0,std::move(p));
    }
    void keys(std::initializer_list<int> list) {
        std::vector<int> sorted(list);std::sort(sorted.begin(),sorted.end());
        put(device+0x88,std::uint64_t(sorted.size()));put(device+0x80,sorted.empty()?Address(0):Address(0x60000));
        for(std::size_t i=0;i<sorted.size();++i) {
            const Address n=0x60000+i*0x40;put(n,Address(0));put(n+8,i+1<sorted.size()?n+0x40:Address(0));put(n+0x1c,sorted[i]);
        }
    }
};
void gates() {
    {
        Fixture f;f.put(f.manager+0xa0,Address(0x90000));f.put(0x90088,std::uint64_t(1));f.put(0x900a0,0);
        auto r=f.policy().readDown(f.device,f.hid,15);
        check(r.valid && !r.entered && !f.maps && !f.contexts,"another selected device's native key suppresses this source before DOWN gates");
        f.put(0x90088,std::uint64_t(0));f.put(0x900a0,4);r=f.policy().readDown(f.device,f.hid,15);
        check(r.valid && !r.entered,"another selected device's continuous operation suppresses this source");
        f.put(0x900a0,0);r=f.policy().readDown(f.device,f.hid,15);
        check(r.valid && r.entered && f.get<Address>(f.manager+0xa0)==0x90000,"idle predecessor admits source without mutating manager selection");
        f.memory.erase(0x90088);check(!f.policy().readDown(f.device,f.hid,15).valid,"unreadable selected source is not guessed idle");
    }
    {
        Fixture f;const auto r=f.policy().readDown(f.device,f.hid,15);
        check(r.valid && r.entered && r.logicalKey==15 && f.maps==1 && !f.locked,"ordinary native DOWN admitted without state writes");
    }
    for(bool global:{false,true}) {
        Fixture f;if(global)f.put(0x11df75768ULL,(unsigned char)1);else f.context=true;
        const auto r=f.policy().readDown(f.device,f.hid,15);
        check(r.valid && !r.entered && !f.maps && !f.locks,"native early gate precedes remap and pressed lock");
    }
    for(unsigned raw=1;raw<=99;++raw) {
        Fixture f;f.put(0x11df7b0d9ULL,(unsigned char)1);
        const auto r=f.policy().readDown(f.device,f.hid,raw);
        const std::array<unsigned,21> rejected{9,10,11,12,13,14,31,46,47,61,62,78,79,80,81,82,83,94,95,99,0};
        const bool reject=std::find(rejected.begin(),rejected.end(),raw)!=rejected.end();
        check(r.valid && r.entered!=reject,"Replay gate native logical inventory matches exact masks");
    }
    for(unsigned logical:{28,29,30,97}) {
        Fixture f;f.put(0x11df7b0d9ULL,(unsigned char)1);f.remapped=logical;f.replayState=1;
        auto r=f.policy().readDown(f.device,f.hid,17);check(r.valid && !r.entered && r.logicalKey==logical,"native mode transport state1 is suppressed");
        f.replayState.reset();r=f.policy().readDown(f.device,f.hid,17);check(!r.valid,"unverified provider predicate remains unknown");
    }
    {
        Fixture f;f.put(0x11df75769ULL,(unsigned char)1);
        for(unsigned key:{1,2,3,4,5,6,63,64,65,66})check(!f.policy().readDown(f.device,f.hid,key).entered,"forced Replay gate blocks only its specified logical group");
        f.replayState=0;check(f.policy().readDown(f.device,f.hid,28).entered,"force flag alone does not invent mode transport suppression");
    }
    {
        Fixture f;f.remapped=67;auto r=f.policy().readDown(f.device,f.hid,17);
        check(r.valid && r.entered && r.logicalKey==67,"native debug alternate survives as immutable logical identity");
        f.context.reset();check(!f.policy().readDown(f.device,f.hid,15).valid,"unreadable context is never guessed native admission");
    }
}
void chords() {
    for(const auto &pair:std::array<std::array<int,2>,8>{{{7,8},{7,9},{8,11},{85,51},{90,76},{51,84},{51,76},{84,85}}}) {
        Fixture f;f.keys({pair[0]});check(f.policy().readDown(f.device,f.hid,pair[1]).entered,"native canonical and alternate allowed pairs survive");
    }
    for(const auto &pair:std::array<std::array<int,2>,4>{{{15,16},{7,12},{85,3},{84,91}}}) {
        Fixture f;f.keys({pair[0]});auto r=f.policy().readDown(f.device,f.hid,pair[1]);
        check(r.valid && !r.entered,"native disallowed pair never enters pressed tree");
    }
    {
        Fixture f;f.keys({51,84});check(f.policy().readDown(f.device,f.hid,90).entered,"verified native three-key alternate chord survives");
        f.keys({7,8});auto r=f.policy().readDown(f.device,f.hid,9);check(r.valid && !r.entered,"native pair does not imply arbitrary triple support");
        f.keys({51,84,85});r=f.policy().readDown(f.device,f.hid,86);check(r.valid && !r.entered,"four-key native combination is suppressed");
    }
    {
        Fixture f;f.keys({67});f.remapped=67;check(!f.policy().readDown(f.device,f.hid,17).valid,"raw alias requiring native release/repress is not guessed ordinary DOWN");
    }
}
void observation() {
    Fixture f;
    check(!f.policy().readDown(f.device,f.hid,15,true).valid,"initial absent tree cannot fabricate past DOWN decision");
    auto r=f.policy().pressed(f.device,f.hid,15);check(r.valid && !r.entered,"after-forward actual absence proves no current native pressed ownership");
    f.keys({15});r=f.policy().readDown(f.device,f.hid,15,true);check(r.valid && r.entered && !f.contexts,"initial observation reads existing native state without a fresh context gate");
    f.context=true;r=f.policy().pressed(f.device,f.hid,15);check(r.valid && r.entered,"after-forward native ownership follows tree rather than changed global prediction");
    f.put(0x60008,Address(0x60000));check(!f.policy().pressed(f.device,f.hid,15).valid,"malformed cyclic tree is bounded and unavailable");
    f.keys({15});f.closeDuringLock=true;check(!f.policy().pressed(f.device,f.hid,15).valid && !f.locked,"closing device is revalidated inside balanced lock");
    f.closeDuringLock=false;f.put(f.device+0x288,(unsigned char)0);f.actualLoop=0;
    check(!f.policy().readDown(f.device,f.hid,15).valid,"foreign callback loop cannot access native physical source");
}
}
int main(int argc,char **argv){QCoreApplication app(argc,argv);gates();chords();observation();std::printf("native physical policy: %d checks, %d failures\n",checks,failures);return failures?1:0;}
