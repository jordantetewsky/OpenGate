// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cassert>
#include <cstdio>
#include <stdexcept>
#include "../../../src/platforms/macos/speededitoroperationlease.h"
#include "speed-editor-close-up-observation-checks.h"
#include "speed-editor-consumer-bridge-checks.h"
namespace {
struct NativeEvent {std::uintptr_t vptr=0x11d305ae0ULL;unsigned char padding[0x4c]{};int selector=0,value=0;};
static_assert(offsetof(NativeEvent,selector)==0x54);
int reads=0,pops=0,unlocks=0,activations=0,nextSelector=0,nextValue=0;
bool hasReceiver=true,throws=false;
enum class SignalAction { Normal, Throw, DeleteOwner, Disarm };
SignalAction signalAction=SignalAction::Normal;
QObject *signalOwner=nullptr;
Unbound::MacSpeedEditorOperationReader::Snapshot signalSnapshot;
int snapshotReads=0;
int closeUpReads=0;
bool signalActive=false;
Unbound::MacSpeedEditorOperationReader::Snapshot signalSnapshotReader(std::uintptr_t) {++snapshotReads;return signalSnapshot;}
Unbound::MacSpeedEditorOperationObservation::CloseUpSnapshot closeUpSnapshotReader(
    const Unbound::MacSpeedEditorOperationReader::Snapshot &,std::uintptr_t) {
    ++closeUpReads;Unbound::MacSpeedEditorOperationObservation::CloseUpSnapshot result;
    result.available=true;result.uiOwned=signalSnapshot.transaction?0:1;return result;
}
int pop(void *,int *selector,int *value) {++pops;*selector=nextSelector;*value=nextValue;return 1;}
int reader(void *value) {
    ++reads;if(throws)throw std::runtime_error("native fixture exception");
    auto &event=*static_cast<NativeEvent *>(value);
    if(hasReceiver)OpenGateSpeedEditorOperationPopAt(nullptr,&event.selector,&event.value,0x1010cbfbcULL);
    return 1; // Native reader returns one even without a receiver.
}
int unlock(void *) {++unlocks;return 17;}
void activate(QObject *,const QMetaObject *,int,void **) {
    ++activations;
    if(signalActive) {
        using namespace Unbound::MacSpeedEditorOperationObservation;
        assert(inFlight()>0);
        signalSnapshot.kind=15;signalSnapshot.transaction=1;
        if(signalAction==SignalAction::DeleteOwner) {delete signalOwner;signalOwner=nullptr;}
        if(signalAction==SignalAction::Disarm) {disarm();assert(!arm());}
        if(signalAction==SignalAction::Throw)throw std::runtime_error("admitted native signal exception");
    }
    if(throws)throw std::runtime_error("native fixture exception");
}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    CloseUpObservationChecks::run();
    using namespace Unbound::MacSpeedEditorOperationObservation;
    assert(OpenGateSpeedEditorInstallOperationObserver());
    ConsumerBridgeChecks::install();
    auto &s=state();Unbound::MacSpeedEditorNativeConsumer::state().reader.store(reinterpret_cast<std::uintptr_t>(&reader));
    Unbound::MacSpeedEditorNativeConsumer::state().pop.store(reinterpret_cast<std::uintptr_t>(&pop));Unbound::MacSpeedEditorNativeConsumer::state().unlock.store(reinterpret_cast<std::uintptr_t>(&unlock));
    s.originalActivate.store(reinterpret_cast<std::uintptr_t>(&activate));
    NativeEvent event;nextSelector=307;nextValue=8;
    assert(OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL)==1);
    assert(reads==1 && pops==1 && s.next.load()==0 && !s.windows.pending());
    assert(prepareCapture() && arm());
    OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    assert(s.windows.pending() && s.next.load()==0);
    nextSelector=306;nextValue=19;
    OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    auto rows=drain();assert(rows.size()==1 && rows[0]["selector"]==307 && rows[0]["windowComplete"].toBool());
    assert(rows[0]["beginTicks"].toString().toULongLong()<=rows[0]["endTicks"].toString().toULongLong());
    nextSelector=0;OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    rows=drain();assert(rows.size()==1 && rows[0]["selector"]==306 && !s.windows.pending());
    // A missing receiver leaves stale fields; it must not generate another307.
    hasReceiver=false;event.selector=307;event.value=999;
    OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    assert(!s.windows.pending() && drain().isEmpty() && s.errors.load()==1);
    hasReceiver=true;nextSelector=311;nextValue=10;
    OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);assert(s.windows.pending());
    assert(OpenGateSpeedEditorOperationUnlockAt(reinterpret_cast<void *>(0x11dd35660ULL),0x123)==17);
    rows=drain();assert(rows.size()==1 && !rows[0]["windowComplete"].toBool());
    nextSelector=306;nextValue=10;OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    assert(OpenGateSpeedEditorOperationUnlockAt(reinterpret_cast<void *>(0x11dd35660ULL),0x102d12470ULL)==17);
    rows=drain();assert(rows.size()==1 && rows[0]["windowComplete"].toBool() && rows[0]["completion"]=="native-consumer-unlock");
    nextSelector=307;OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    disarm();rows=drain();assert(rows.size()==1 && rows[0]["completion"]=="capture-disarmed" && !rows[0]["windowComplete"].toBool());
    assert(inFlight()==0 && prepareCapture() && arm());
    throws=true;
    try {OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);assert(false);} catch(const std::runtime_error &) {}
    assert(inFlight()==0 && s.readerDepth==0 && readerScope()==nullptr && !s.windows.pending());
    try {OpenGateSpeedEditorOperationActivate(nullptr,nullptr,0,nullptr);assert(false);} catch(const std::runtime_error &) {}
    assert(activations==1);throws=false;
    assert(OpenGateSpeedEditorOperationUnlock(nullptr)==17 && unlocks==3);
    Unbound::MacSpeedEditorOperationReader::Lifetime lifetime;
    auto *owner=new QObject;Snapshot before;before.valid=true;before.owner=reinterpret_cast<std::uintptr_t>(owner);
    lifetime.capture(before);assert(!lifetime.object.isNull());delete owner;
    assert(lifetime.object.isNull() && !lifetime.after(0).valid);
    disarm();assert(prepareCapture() && arm());
    // Exercise the admitted production signal body with real QObject lifetime.
    // Only the bounded snapshot reader is substituted; QPointer and epoch logic
    // are the same implementation used by the native entry.
    signalOwner=new QObject;signalActive=true;
    signalSnapshot={};signalSnapshot.valid=true;signalSnapshot.owner=reinterpret_cast<std::uintptr_t>(signalOwner);
    const auto signalBefore=signalSnapshot;
    const auto invokeSignal=[&](Unbound::SpeedEditorCaptureEpoch::Token token) {
        OpenGateSpeedEditorOperationSignalWindow(signalOwner,nullptr,0,nullptr,signalBefore,15,3,2,token,0,&signalSnapshotReader,&closeUpSnapshotReader);
    };
    const auto priorActivations=activations;
    invokeSignal(s.capture.token());rows=drain();
    assert(activations==priorActivations+1 && snapshotReads==1 && rows.size()==1);
    assert(rows[0]["stage"]=="detector-signal-window" && rows[0]["completion"]=="native-signal-return");
    assert(rows[0]["windowComplete"].toBool() && rows[0]["sameOwner"].toBool());
    assert(rows[0]["after"].toObject()["available"].toBool() && rows[0]["after"].toObject()["uiOperationKind"]==15);
    assert(closeUpReads==2 && rows[0]["closeUpBefore"].toObject()["uiOwnedFlag332"]==1 &&
        rows[0]["closeUpAfter"].toObject()["uiOwnedFlag332"]==0);
    assert(inFlight()==0);
    signalAction=SignalAction::Throw;
    try {invokeSignal(s.capture.token());assert(false);} catch(const std::runtime_error &) {}
    rows=drain();assert(activations==priorActivations+2 && snapshotReads==2 && rows.size()==1);
    assert(!rows[0]["windowComplete"].toBool() && rows[0]["completion"]=="native-exception");
    assert(rows[0]["sameOwner"].toBool() && inFlight()==0);
    assert(closeUpReads==4);
    signalAction=SignalAction::DeleteOwner;invokeSignal(s.capture.token());rows=drain();
    assert(activations==priorActivations+3 && snapshotReads==2 && rows.size()==1);
    assert(rows[0]["windowComplete"].toBool() && !rows[0]["sameOwner"].toBool());
    assert(!rows[0]["after"].toObject()["available"].toBool() && inFlight()==0);
    assert(closeUpReads==5 && !rows[0]["closeUpAfter"].toObject()["available"].toBool());
    signalActive=false;const auto staleToken=s.capture.token();disarm();assert(prepareCapture() && arm());
    // A previously admitted epoch cannot leak a signal row into a new capture.
    invokeSignal(staleToken);assert(activations==priorActivations+4 && drain().isEmpty() && inFlight()==0);
    assert(closeUpReads==5); // No forensic reads for an unadmitted capture epoch.
    signalOwner=new QObject;signalActive=true;signalAction=SignalAction::Disarm;
    signalSnapshot.owner=reinterpret_cast<std::uintptr_t>(signalOwner);
    OpenGateSpeedEditorOperationSignalWindow(signalOwner,nullptr,0,nullptr,signalSnapshot,15,3,2,s.capture.token(),0,&signalSnapshotReader,&closeUpSnapshotReader);
    assert(activations==priorActivations+5 && inFlight()==0 && drain().isEmpty());
    assert(closeUpReads==6); // Disarming inside native activation suppresses the after diagnostic read.
    delete signalOwner;signalOwner=nullptr;signalActive=false;
    assert(prepareCapture() && arm());
    // Bounded callback storage declares loss and drains in bounded batches.
    Event synthetic;synthetic.window.complete=true;
    for(unsigned i=0;i<s.records.size()+3;++i)record(synthetic,s.capture.token());
    assert(s.drops.load()==3 && drain().size()==256 && unread());
    disarm();
    ConsumerBridgeChecks::forwarded(reads,pops,unlocks);
    // Capture disarm/reset must leave the independent delivery subscriber active.
    assert(prepareCapture());
    const auto previousReads=reads,previousPops=pops;
    OpenGateSpeedEditorOperationReadAt(&event,0x102d061b4ULL);
    assert(reads==previousReads+1 && pops==previousPops+1 && drain().isEmpty());
    ConsumerBridgeChecks::forwarded(reads,pops,unlocks);
    std::puts("PASS: native operation observer forwards once, observes admitted signal lifetimes/exceptions, rejects stale epochs, and bounds capture");
}
