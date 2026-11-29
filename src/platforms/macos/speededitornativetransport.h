// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativenodeownership.h"
#include "speededitorconsumerlease.h"
#include "speededitoroperationreader.h"
#include <QList>
#include <QEvent>
#include <memory>
#include <mutex>

namespace Unbound::MacSpeedEditorNativeTransport {
// Correspondence only: caller eligibility -> actual native queue node -> real
// transport event -> completed native handler. No profile, gesture or mode state.
using Handle=std::uint64_t;
using Eligibility=std::shared_ptr<const std::atomic_bool>;
using NodeRemoval=MacSpeedEditorNativeNodeOwnership::Removal;
using Emission=MacSpeedEditorNativeNodeOwnership::Emission;
class Broker {
public:
    struct Result {Handle handle=0;bool ok=false;const char *reason="";};
    Handle reserve(Eligibility eligible) {
        if(!eligible || !eligible->load())return 0;
        std::lock_guard<std::mutex> lock(mutex);
        for(auto &record:records)if(!record.handle) {
            if(next==UINT64_MAX)return 0;
            record.handle=++next;record.eligible=std::move(eligible);return record.handle;
        }
        return 0;
    }
    bool bindLease(Handle handle,Eligibility eligible,const MacSpeedEditorNativeModeIntent::Snapshot &intent,std::uintptr_t device) {
        std::lock_guard<std::mutex> lock(mutex);auto *record=find(handle);
        if(!record || record->leaseBound || !eligible || !MacSpeedEditorNativeModeIntent::matches(intent.generation,device,intent.revision))return false;
        record->leaseBound=true;record->nativeLease=std::move(eligible);record->intent=intent;record->nativeDevice=device;return current(*record);
    }
    void modeFinished(Handle handle,bool ok,Emission emission,const char *reason="native-mode-request-failed") {
        std::lock_guard<std::mutex> lock(mutex);auto *record=find(handle);if(!record)return;
        record->modeDone=true;
        if(!ok || emission==Emission::Failed)fail(*record,reason);
        // Absence alone cannot distinguish native context-gated NoAction from
        // a missing/changed enqueue seam. Never release the original action on
        // an unobserved stop; gated NoAction requires its explicit native exit receipt.
        else if(emission==Emission::None)fail(*record,"native-stop-enqueue-not-observed");
        else if(emission==Emission::NativeNoAction) {
            if(record->node || record->consuming || record->event)fail(*record,"native-notification-noaction-conflicts-with-queue");
            else {record->nativeDone=true;record->reason="native-notification-skipped-by-native-gate";}
        }
        else if(!record->node && !record->consuming && !record->event && !record->nativeDone && !record->failed)
            fail(*record,"native-stop-node-correspondence-lost");
        releaseFinished(*record);
    }
    void cancel(Handle handle,const char *reason="native-source-retired") {
        std::lock_guard<std::mutex> lock(mutex);if(auto *record=find(handle))fail(*record,reason);
    }
    void queued(Handle handle,std::uintptr_t owner,std::uintptr_t node) noexcept {
        std::lock_guard<std::mutex> lock(mutex);auto *record=find(handle);if(!record)return;
        if(!record->leaseBound || record->node || record->consuming || record->event || !owner || !node) {
            fail(*record,"native-stop-duplicate-node");return;
        }
        // Address reuse cannot transfer a predecessor's source authority.
        for(auto &old:records)if(old.handle && old.node==node) {
            old.node=0;fail(old,"native-stop-node-reused");releaseFinished(old);
        }
        record->owner=owner;record->node=node;
    }
    Handle removed(std::uintptr_t node,std::uintptr_t owner,NodeRemoval why,int *selector,int *value,bool admittedReader) noexcept {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto &record:records)if(record.handle && record.node==node) {
            record.node=0;
            if(why!=NodeRemoval::Pop) {
                fail(record,why==NodeRemoval::Evicted?"native-stop-node-evicted":"native-stop-owner-destroyed");
                releaseFinished(record);return 0;
            }
            // Original pop has copied its values and unlinked this exact node.
            // Selector0 is its own empty-queue result, and both verified GUI
            // consumers exit before dispatching it. Never alter a sibling pop.
            const bool payload=selector && value && *selector==605 && *value==0;
            if(record.owner!=owner || !admittedReader || !payload || !current(record)) {
                if(payload)*selector=0;
                fail(record,current(record)?"native-stop-consumer-unverified":"native-source-retired");
                releaseFinished(record);return 0;
            }
            record.consuming=true;return record.handle;
        }
        return 0;
    }
    bool posted(Handle handle,std::uintptr_t receiver,std::uintptr_t event) noexcept {
        std::lock_guard<std::mutex> lock(mutex);auto *record=find(handle);
        if(!record || !record->consuming || record->event || !receiver || !event)return false;
        for(auto &old:records)if(old.handle && old.event==event) {
            old.event=0;fail(old,"native-stop-event-reused");releaseFinished(old);
        }
        record->receiver=receiver;record->event=event;return true;
    }
    void consumerFinished(Handle handle,bool normal,bool requiresPosted=false) noexcept {
        std::lock_guard<std::mutex> lock(mutex);auto *record=find(handle);if(!record)return;
        record->consuming=false;
        if(!normal)fail(*record,"native-stop-consumer-interrupted");
        else if(!record->event && requiresPosted)fail(*record,"native-stop-transport-event-not-observed");
        else if(!record->event) {
            record->nativeDone=true;
            // This is an exact processing receipt. It does not assert playback
            // changed: native context gates may have selected NoAction.
            record->reason="native-consumer-returned-without-transport-event";
        }
        releaseFinished(*record);
    }
    struct Dispatch {Handle handle=0;bool invoke=true;};
    Dispatch dispatch(std::uintptr_t receiver,std::uintptr_t event) noexcept {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto &record:records)if(record.handle && record.event==event) {
            const bool valid=record.receiver==receiver && current(record) && !record.dispatching;
            if(!valid)fail(record,"native-source-retired-before-stop");
            else record.dispatching=true;
            return {record.handle,valid};
        }
        return {};
    }
    void dispatched(Handle handle,bool normal) noexcept {
        std::lock_guard<std::mutex> lock(mutex);auto *record=find(handle);if(!record)return;
        record->dispatching=false;record->event=0;record->receiver=0;
        if(!normal)fail(*record,"native-stop-handler-interrupted");
        else if(!current(*record))fail(*record,"native-source-retired-during-stop");
        else record->nativeDone=true;
        releaseFinished(*record);
    }
    void eventDestroyed(std::uintptr_t event) noexcept {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto &record:records)if(record.handle && record.event==event) {
            record.event=0;record.receiver=0;fail(record,"native-stop-event-destroyed");releaseFinished(record);
        }
    }
    void ownerDestroyed(std::uintptr_t owner) noexcept {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto &record:records)if(record.handle && record.owner==owner)fail(record,"native-stop-owner-destroyed");
    }
    QList<Result> take(Handle handle=0) {
        QList<Result> result;std::lock_guard<std::mutex> lock(mutex);
        for(auto &record:records)if(record.handle && (!handle || record.handle==handle) && !record.reported) {
            if(!current(record))fail(record,"native-source-retired");
            if(!record.failed && !(record.modeDone && record.nativeDone))continue;
            result.append({record.handle,!record.failed,record.reason});record.reported=true;
            releaseFinished(record);
        }
        return result;
    }
    bool pending(Handle handle=0) const {
        std::lock_guard<std::mutex> lock(mutex);
        for(const auto &record:records)if(record.handle && (!handle || record.handle==handle))return true;return false;
    }
private:
    struct Record {
        Handle handle=0;Eligibility eligible,nativeLease;
        MacSpeedEditorNativeModeIntent::Snapshot intent;std::uintptr_t nativeDevice=0;
        std::uintptr_t owner=0,node=0,event=0,receiver=0;
        bool leaseBound=false,modeDone=false,nativeDone=false,consuming=false,dispatching=false,failed=false,reported=false;
        const char *reason="";
    };
    mutable std::mutex mutex;std::array<Record,128> records{};Handle next=0;
    Record *find(Handle handle){for(auto &record:records)if(handle && record.handle==handle)return &record;return nullptr;}
    static bool current(const Record &record) {
        return !record.failed && record.eligible && record.eligible->load(std::memory_order_acquire) &&
            (!record.leaseBound || (record.nativeLease && record.nativeLease->load(std::memory_order_acquire) &&
                MacSpeedEditorNativeModeIntent::matches(record.intent.generation,record.nativeDevice,record.intent.revision)));
    }
    static void fail(Record &record,const char *reason){if(!record.failed){record.failed=true;record.reason=reason;}}
    static void releaseFinished(Record &record) {
        if(record.reported && record.modeDone && !record.node && !record.event && !record.consuming && !record.dispatching)record={};
    }
};
inline Broker &broker(){static auto *value=new Broker;return *value;}
}
