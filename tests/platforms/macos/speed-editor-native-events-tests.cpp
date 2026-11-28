// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include <vector>
#include "../../../src/platforms/macos/speededitorenqueuelease.h"

namespace {
int calls=0;
void *received=nullptr;
int a=0,b=0,c=0;
void target(void *pointer,int first,int second,int third) {
    ++calls;received=pointer;a=first;b=second;c=third;
}
void throwingTarget(void *,int,int,int) {throw std::runtime_error("native fixture exception");}
void dialTarget(void *pointer) {++calls;received=pointer;}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    using namespace Unbound::MacSpeedEditorEvents;
    int failures=0,checks=0;
    auto check=[&](bool ok,const char *message){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    check(origin(0x1009b399cULL+4096,4096)==Origin::Press,"press origin uses native slide");
    const auto negativeSlide=std::uintptr_t(0)-0x1000000;
    check(origin(0x1009b399cULL+negativeSlide,negativeSlide)==Origin::Press,
        "negative relocation still identifies the exact native press return site");
    check(origin(0x1009b3998ULL+negativeSlide,negativeSlide)==Origin::Other,
        "negative relocation does not admit a nearby instruction");
    check(origin(0x1009b0e48ULL,0)==Origin::Release,"release origin");
    check(origin(0x1009b0bd4ULL,0)==Origin::Dial,"ordinary dial origin");
    check(origin(0x1009b0c08ULL,0)==Origin::HeldDial,"held dial remains distinct");
    check(origin(0x1009b0c74ULL,0)==Origin::Shuttle,"shuttle remains distinct");
    check(origin(0x1009b22d0ULL,0)==Origin::Mode,"mode request is not a committed mode");
    check(origin(1,4096)==Origin::Other,"invalid return address cannot underflow");
    check(origin(0x1009b3998ULL,0)==Origin::Other,"nearby call instruction is not accepted return site");
    auto &s=state();
    check(prepareCapture(),"idle capture storage prepares");
    s.originalEnqueue.store(reinterpret_cast<std::uintptr_t>(&target));
    s.originalDial.store(reinterpret_cast<std::uintptr_t>(&dialTarget));
#if defined(__aarch64__)
    int token=0;
    OpenGateSpeedEditorSharedEnqueueEntry(&token,-7,42,1);
    check(calls==1 && received==&token && a==-7 && b==42 && c==1,"ABI tail forwards exact arguments once while disarmed");
    s.originalEnqueue.store(reinterpret_cast<std::uintptr_t>(&throwingTarget));
    bool caught=false;
    void (*volatile nativeSlot)(void *,int,int,int)=&OpenGateSpeedEditorSharedEnqueueEntry;
    try {nativeSlot(nullptr,0,0,0);}catch(const std::runtime_error &){caught=true;}
    check(caught,"native exception unwinds through original caller after tail forwarding");
    s.originalEnqueue.store(reinterpret_cast<std::uintptr_t>(&target));
#endif
    Event ignored;record(ignored);
    check(s.next.load()==0,"disarmed recorder does not allocate slots");
    s.capture.arm();
    std::array<unsigned char,192> device{};
    const int mode=3,held=9,heldOwner=4;const std::uint64_t pressed=2;
    std::memcpy(device.data()+0x90,&mode,sizeof(mode));
    std::memcpy(device.data()+0xa0,&held,sizeof(held));
    std::memcpy(device.data()+0xa4,&heldOwner,sizeof(heldOwner));
    std::memcpy(device.data()+0x88,&pressed,sizeof(pressed));
    Frame frame{};frame.link=0x1009b399cULL;
    frame.arguments[1]=308;frame.arguments[2]=1;frame.preserved[0]=reinterpret_cast<std::uintptr_t>(device.data());frame.preserved[2]=1;
    check(observe(frame)==s.originalEnqueue.load(),"observer returns forwarding address");
    const auto &down=s.entries[0].event;
    check(s.entries[0].ready.load() && down.key==1 && down.selector==308 && down.value==1 && down.origin==Origin::Press,"provenance captures logical down");
    check(down.stateReadable && down.mode==3 && down.held==9 && down.heldOwner==4 && down.pressed==2,
        "bounded device state includes held operation and logical owner separately");
    frame.link=0x1009b0e48ULL;frame.arguments[2]=0;frame.preserved[0]=0;frame.preserved[1]=reinterpret_cast<std::uintptr_t>(device.data());
    observe(frame);
    check(s.entries[1].event.origin==Origin::Release && s.entries[1].event.device==reinterpret_cast<std::uintptr_t>(device.data()),"release uses x20 instead of press x19");
#if defined(__aarch64__)
    struct Payload {std::uintptr_t vptr;double amount;std::uint64_t flag;void *device;} payload{0,1.25,0,device.data()};
    const int previous=calls;
    OpenGateSpeedEditorDialEntry(&payload);
    check(calls==previous+1 && received==&payload,"queued native dial is called exactly once");
    check(s.entries[2].event.origin==Origin::DialBegin && !s.entries[2].event.stateReadable && s.entries[2].event.movement==1.25,"queued payload does not dereference unregistered device");
    check(s.entries[3].event.origin==Origin::DialEnd && s.entries[3].event.device==0,"dial completion never rereads possibly destroyed device");
#endif
    const auto beforeStorm=s.next.load();
    const auto dialBefore=s.dialSeen.load();
    for(unsigned n=0;n<State::dialCapacity+1000;++n){Event e;e.origin=Origin::Dial;record(e);}
    check(s.next.load()==beforeStorm+State::dialCapacity-dialBefore,"dial storm stops at its own quota");
    Event lateButton;lateButton.origin=Origin::Press;lateButton.key=3;lateButton.selector=310;
    const auto lateIndex=s.next.load();record(lateButton);
    check(s.entries[lateIndex].ready.load() && s.entries[lateIndex].event.key==3,"button remains observable after dial quota is exhausted");
    const auto producerStart=s.next.load();
    std::vector<std::thread> producers;
    for(int thread=0;thread<8;++thread)producers.emplace_back([thread]{
        for(int n=0;n<5000;++n){Event event;event.selector=1000+thread;event.value=n;record(event);}
    });
    for(auto &thread:producers)thread.join();
    check(s.next.load()>s.entries.size() && s.capture.inFlight()==0,"overflow is bounded and writers settle");
    bool allReady=true,allValid=true;
    for(unsigned i=producerStart;i<s.entries.size();++i){allReady&=s.entries[i].ready.load();allValid&=s.entries[i].event.selector>=1000 && s.entries[i].event.selector<1008;}
    check(allReady && allValid,"concurrent producers publish complete distinct records");
    s.capture.disarm();
    const auto before=s.next.load();record({});
    check(before==s.next.load(),"stop prevents new samples without resetting live storage");
#if defined(__aarch64__)
    OpenGateSpeedEditorSharedEnqueueEntry(nullptr,7,8,9);
    check(a==7 && b==8 && c==9,"late native caller still forwards after disarm");
#endif
    std::printf("native event forwarding: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
