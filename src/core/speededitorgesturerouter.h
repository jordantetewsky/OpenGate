// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturesession.h"
#include "speededitornativesource.h"
#include <QHash>
#include <QList>
#include <QStringList>
#include <optional>

namespace Unbound {
// Owns per-binding/per-device recognizers and their deferred gesture results.
// It never dispatches commands, edits profiles, or interprets native contexts.
class SpeedEditorGestureRouter {
public:
    struct Input {
        quint64 token=0;int logicalKey=0;quintptr device=0;quint64 epoch=0;bool pressed=true;
        QStringList modifiers{};
        quint64 pressSequence=0,wheelRevision=0;
        bool wheel=false;
        qint32 wheelUnits=0;
        double jogScale=0;
        SpeedEditorNativeSource nativeSource{};
    };
    struct Gesture {Input input;QString gesture;bool repeated=false;};
    explicit SpeedEditorGestureRouter(SpeedEditorGestureSession::Factory factory={}):state(std::make_shared<State>()) {state->factory=std::move(factory);}
    bool configure(quint64 token,bool pairedEdges,bool doublePress) {
        Entry entry;entry.policy={pairedEdges,doublePress?3:1};
        if(pairedEdges) {
            entry.first=create(token,entry.policy);
            if(!entry.first)return false;
        }
        state->entries.insert(token,std::move(entry));return true;
    }
    void clear() {state->entries.clear();state->pending.clear();state->failure.clear();}
    void reconcile(const std::function<bool(const Input &)> &current) {
        if(!current)return;
        // Validate copied inputs outside map iteration: an adapter may reenter
        // profile/context cancellation. Weak sessions cannot revive removed
        // recognizers, and another device's pending family stays untouched.
        const auto owner=state;
        struct Candidate {quint64 token;quintptr device;Input input;std::weak_ptr<Session> session;};
        QList<Candidate> candidates;
        for(auto entry=owner->entries.cbegin();entry!=owner->entries.cend();++entry)
            for(auto device=entry->devices.cbegin();device!=entry->devices.cend();++device)
                for(const auto &session:*device)if(session->hasInput)candidates.append({entry.key(),device.key(),session->last,session});
        for(const auto &candidate:candidates)if(!current(candidate.input)) {
            const auto session=candidate.session.lock();if(!session)continue;
            auto entry=owner->entries.find(candidate.token);if(entry==owner->entries.end())continue;
            removeSession(*entry,candidate.device,session);
        }
    }
    void suspend(bool value) {
        if(state->suspended==value)return;
        state->suspended=value;
        if(value) {
            state->pending.clear();
            for(auto it=state->entries.begin();it!=state->entries.end();++it) {it->devices.clear();it->first.reset();}
        }
    }
    void edge(const Input &input,std::optional<SpeedEditorGesturePolicy> policy={}) {
        if(state->suspended || !state->failure.isEmpty())return;
        auto found=state->entries.find(input.token);if(found==state->entries.end())return;
        auto effective=policy.value_or(found->policy);
        if(!effective.valid()){fail(*state,"native-detector-policy-unavailable");return;}
        auto physical=currentSession(*found,input);
        if(!input.pressed) {
            if(!physical)return;
            physical->down=false;physical->detector->edge(false);return;
        }
        // Repeated down cannot create another recognizer for the held physical
        // key, even if a native gate changes before its release arrives.
        const auto existingDevice=found->devices.constFind(input.device);
        if(existingDevice!=found->devices.cend())for(const auto &existing:*existingDevice)if(existing->down)return;
        const quint16 family=effective.nativeFamily && input.nativeSource.valid && input.nativeSource.entered?
            input.nativeSource.logicalKey:0;
        auto session=sessionForLayer(*found,input.device,family,input.modifiers);
        // FULL VIEW refreshes its native flags/gate only with no active timer.
        // Custom/Disabled double has no Native family and never uses this rule.
        if(session && session->last.modifiers==input.modifiers && session->policy.refreshWhenIdle &&
           effective.refreshWhenIdle && session->detector->pendingRecognition())effective=session->policy;
        if(!effective.paired) {
            removeSession(*found,input.device,session);
            append(*state,{input,"press"});return;
        }
        if(session && (session->wheelUsed || session->policy!=effective)) {
            removeSession(*found,input.device,session);session.reset();
        }
        if(!session) {
            if(!found->devices.contains(input.device) && found->devices.size()>=deviceCapacity) {
                fail(*state,"gesture-device-capacity-exceeded");return;
            }
            if(found->devices.value(input.device).size()>=recognizerCapacity) {
                fail(*state,"gesture-recognizer-capacity-exceeded");return;
            }
            if(found->first && found->first->policy!=effective)found->first.reset();
            session=found->first?std::move(found->first):create(input.token,effective);
            if(!session){fail(*state,"native-detector-unavailable");return;}
            session->family=family;found->devices[input.device].append(session);
        }
        session->down=true;session->heldGesture.clear();
        // Each family's delayed result retains the modifier and Native source
        // captured on its own down, even when another family is pressed later.
        session->last=input;session->hasInput=true;session->detector->edge(true);
    }
    void useWheel(const Input &input) {
        const auto entry=state->entries.constFind(input.token);if(entry==state->entries.cend())return;
        if(const auto session=currentSession(*entry,input))session->wheelUsed=true;
    }
    QList<Gesture> take() {auto result=std::move(state->pending);state->pending.clear();return result;}
    bool isHeld(const Input &input) const {
        const auto entry=state->entries.constFind(input.token);if(entry==state->entries.cend())return false;
        const auto session=currentSession(*entry,input);return session && !session->wheelUsed;
    }
    bool hasPending() const {return !state->pending.isEmpty();}
    bool recognizedHold(const Input &input) const {return !heldGesture(input).isEmpty();}
    QString heldGesture(const Input &input) const {
        const auto entry=state->entries.constFind(input.token);if(entry==state->entries.cend())return {};
        const auto session=currentSession(*entry,input);return session?session->heldGesture:QString();
    }
    QString failure() const {return state->failure;}
private:
    // Native logical IDs are below100; a valid profile has at most43 button
    // modifiers plus its ordinary layer. Keep all valid layers, bounded.
    static constexpr int deliveryCapacity=1024,deviceCapacity=8,recognizerCapacity=100*44;
    struct Session {Input last;quint16 family=0;bool hasInput=false,down=false,wheelUsed=false;QString heldGesture;SpeedEditorGesturePolicy policy;std::shared_ptr<SpeedEditorGestureSession> detector;};
    struct Entry {SpeedEditorGesturePolicy policy;std::shared_ptr<Session> first;QHash<quintptr,QList<std::shared_ptr<Session>>> devices;};
    struct State {
        SpeedEditorGestureSession::Factory factory;
        QHash<quint64,Entry> entries;QList<Gesture> pending;
        bool suspended=false;QString failure;
    };
    std::shared_ptr<State> state;
    static std::shared_ptr<Session> currentSession(const Entry &entry,const Input &input) {
        const auto device=entry.devices.constFind(input.device);if(device==entry.devices.cend())return {};
        for(const auto &session:*device)if(session->down && session->last.pressSequence==input.pressSequence)return session;
        return {};
    }
    static std::shared_ptr<Session> sessionForLayer(const Entry &entry,quintptr deviceId,quint16 family,const QStringList &modifiers) {
        const auto device=entry.devices.constFind(deviceId);if(device==entry.devices.cend())return {};
        for(const auto &session:*device)if(session->family==family && session->last.modifiers==modifiers)return session;
        return {};
    }
    static void removeSession(Entry &entry,quintptr deviceId,const std::shared_ptr<Session> &session) {
        if(!session)return;
        auto device=entry.devices.find(deviceId);if(device==entry.devices.end())return;
        device->removeAll(session);if(device->isEmpty())entry.devices.erase(device);
    }
    static void fail(State &state,const QString &reason) {
        state.failure=reason;state.pending.clear();
    }
    static void append(State &state,Gesture gesture) {
        if(!state.failure.isEmpty())return;
        if(state.pending.size()>=deliveryCapacity) {
            fail(state,"gesture-delivery-capacity-exceeded");return;
        }
        state.pending.append(std::move(gesture));
    }
    std::shared_ptr<Session> create(quint64 token,SpeedEditorGesturePolicy policy) {
        if(!state->factory)return {};
        auto session=std::make_shared<Session>();session->policy=policy;
        const std::weak_ptr<State> owner=state;const std::weak_ptr<Session> weakSession=session;
        session->detector=state->factory(policy,[owner,weakSession,token](const QString &gesture) {
            const auto current=owner.lock();const auto captured=weakSession.lock();
            if(!current || !captured || !captured->hasInput || current->suspended || !current->entries.contains(token))return;
            if(gesture=="double_hold" && captured->policy.flags!=7)return;
            const bool held=gesture=="hold" || gesture=="double_hold";
            if(held && !captured->down)return;
            if(held)captured->heldGesture=gesture;
            if(captured->wheelUsed && !held)return;
            append(*current,{captured->last,gesture});
        });
        return session->detector?session:std::shared_ptr<Session>();
    }
};
}
