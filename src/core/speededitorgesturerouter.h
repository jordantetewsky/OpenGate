// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturesession.h"
#include <QHash>
#include <QList>
#include <QStringList>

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
    };
    struct Gesture {Input input;QString gesture;bool repeated=false;};
    explicit SpeedEditorGestureRouter(SpeedEditorGestureSession::Factory factory={}):state(std::make_shared<State>()) {state->factory=std::move(factory);}
    bool configure(quint64 token,bool pairedEdges,bool doublePress) {
        Entry entry;entry.paired=pairedEdges;entry.doubles=doublePress;
        if(pairedEdges) {
            entry.first=create(token,doublePress);
            if(!entry.first)return false;
        }
        state->entries.insert(token,std::move(entry));return true;
    }
    void clear() {state->entries.clear();state->pending.clear();state->failure.clear();}
    void suspend(bool value) {
        if(state->suspended==value)return;
        state->suspended=value;
        if(value) {
            state->pending.clear();
            for(auto it=state->entries.begin();it!=state->entries.end();++it) {it->devices.clear();it->first.reset();}
        }
    }
    void edge(const Input &input) {
        if(state->suspended || !state->failure.isEmpty())return;
        auto found=state->entries.find(input.token);if(found==state->entries.end())return;
        if(!found->paired) {if(input.pressed)append(*state,{input,"press"});return;}
        auto session=found->devices.value(input.device);
        if(session && input.pressed && !session->down && session->hasInput &&
            (session->wheelUsed || session->last.modifiers!=input.modifiers)) {
            // A second tap with another modifier is a different gesture.
            found->devices.remove(input.device);session.reset();
        }
        if(!session) {
            // A release arriving after cancellation cannot begin a new gesture.
            if(!input.pressed)return;
            if(found->devices.size()>=deviceCapacity) {
                fail(*state,"gesture-device-capacity-exceeded");return;
            }
            session=found->first?std::move(found->first):create(input.token,found->doubles);
            if(!session){fail(*state,"native-detector-unavailable");return;}
            found->devices.insert(input.device,session);
        }
        if(!input.pressed && !session->down)return;
        if(input.pressed && session->down)return;
        session->down=input.pressed;
        // Delayed single/double callbacks keep the modifier held on key-down,
        // even when the modifier itself is released before this key is released.
        if(input.pressed)session->last=input;
        session->hasInput=true;
        session->detector->edge(input.pressed);
    }
    void useWheel(const Input &input) {
        const auto entry=state->entries.constFind(input.token);
        if(entry==state->entries.cend())return;
        const auto session=entry->devices.value(input.device);
        if(session && session->down)session->wheelUsed=true;
    }
    QList<Gesture> take() {auto result=std::move(state->pending);state->pending.clear();return result;}
    bool isHeld(const Input &input) const {
        const auto entry=state->entries.constFind(input.token);
        if(entry==state->entries.cend())return false;
        const auto session=entry->devices.value(input.device);
        return session && session->down && !session->wheelUsed && session->last.pressSequence==input.pressSequence;
    }
    bool hasPending() const {return !state->pending.isEmpty();}
    QString failure() const {return state->failure;}
private:
    static constexpr int deliveryCapacity=1024,deviceCapacity=8;
    struct Session {Input last;bool hasInput=false,down=false,wheelUsed=false;std::shared_ptr<SpeedEditorGestureSession> detector;};
    struct Entry {bool paired=false,doubles=false;std::shared_ptr<Session> first;QHash<quintptr,std::shared_ptr<Session>> devices;};
    struct State {
        SpeedEditorGestureSession::Factory factory;
        QHash<quint64,Entry> entries;QList<Gesture> pending;
        bool suspended=false;QString failure;
    };
    std::shared_ptr<State> state;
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
    std::shared_ptr<Session> create(quint64 token,bool doubles) {
        if(!state->factory)return {};
        auto session=std::make_shared<Session>();
        const std::weak_ptr<State> owner=state;const std::weak_ptr<Session> weakSession=session;
        session->detector=state->factory(doubles,[owner,weakSession,token](const QString &gesture) {
            const auto current=owner.lock();const auto captured=weakSession.lock();
            if(!current || !captured || !captured->hasInput || current->suspended || !current->entries.contains(token))return;
            if(captured->wheelUsed && gesture!="hold")return;
            append(*current,{captured->last,gesture});
        });
        return session->detector?session:std::shared_ptr<Session>();
    }
};
}
