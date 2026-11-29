// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorruntimecommands.h"
#include "speededitorgesturerouter.h"
#include <atomic>

namespace Unbound {
// Tracks preparation of an original gesture's native source effects. Physical
// and context ownership stay with the existing input/runtime ports; platforms
// correlate this eligibility ticket with their own native completion boundary.
class SpeedEditorOriginalDelivery {
public:
    using Input=SpeedEditorGestureRouter::Input;
    using Context=SpeedEditorRuntimeCommands::Context;
    using Command=NativeCommandIdentity::Command;
    struct SourceRequest {
        Input input;Context context;Command command;
        std::shared_ptr<const std::atomic_bool> eligible;
        bool requiresHeld=false;
    };
    struct Result {bool ok=false;QString reason;};
    // Prepare and completion run on the GUI thread. Platforms marshal any HID
    // or native-lock callbacks before invoking completion; only eligibility is
    // intentionally readable across threads.
    using Completion=std::function<void(Result)>;
    using Port=std::function<Result(const SourceRequest &,Completion)>;
    enum class Status { Pending,Ready,Unavailable };
    struct Preparation {Status status=Status::Unavailable;QString reason;};
    explicit SpeedEditorOriginalDelivery(Port port={}):state(std::make_shared<State>()) {state->port=std::move(port);}
    ~SpeedEditorOriginalDelivery(){cancel();}
    bool ready(const Input &input,const Context &context,const Command &command) const {
        for(const auto &work:state->work)if(work->request.input.token==input.token && work->request.input.device==input.device &&
            same(work->request,input,context,command))return work->result.status==Status::Ready;
        return false;
    }
    Preparation prepare(const Input &input,const Context &context,const Command &command,bool requiresHeld=false) {
        const auto s=state;
        if(!s->port){s->failure="native-source-protocol-unavailable";return {Status::Unavailable,s->failure};}
        for(int i=s->work.size()-1;i>=0;--i) {
            const auto existing=s->work[i];
            if(existing->request.input.token!=input.token || existing->request.input.device!=input.device)continue;
            if(same(existing->request,input,context,command))return existing->result;
            existing->eligible->store(false);s->work.removeAt(i);
        }
        if(s->work.size()>=capacity){s->failure="native-source-preparation-capacity-exceeded";return {Status::Unavailable,s->failure};}
        const auto work=std::make_shared<Work>();
        work->request={input,context,command,work->eligible,requiresHeld};s->work.append(work);
        const std::weak_ptr<Work> weak=work;
        const std::weak_ptr<State> owner=s;
        const auto completion=[weak,owner](Result result) {
            const auto retained=weak.lock();
            const auto state=owner.lock();
            if(!state || !retained || !retained->eligible->load() || retained->result.status!=Status::Pending)return;
            state->failure=result.ok?QString():result.reason;
            retained->result={result.ok?Status::Ready:Status::Unavailable,std::move(result.reason)};
        };
        const auto port=s->port;
        const auto accepted=port(work->request,completion);
        if(!work->eligible->load())return {Status::Unavailable,"native-source-preparation-retired"};
        if(!accepted.ok) {
            work->eligible->store(false);
            work->result={Status::Unavailable,accepted.reason};
            s->failure=accepted.reason;
        }
        return work->result;
    }
    void reconcile(const std::function<bool(const SourceRequest &)> &current) {
        if(!current)return;
        const auto s=state;const auto snapshot=s->work;
        for(const auto &work:snapshot)if(!current(work->request)) {
            work->eligible->store(false);s->work.removeAll(work);
        }
    }
    void cancel() {
        const auto s=state;
        for(const auto &work:s->work)work->eligible->store(false);
        s->work.clear();s->failure.clear();
    }
    QString failure() const {return state->failure;}
    bool pending() const {
        for(const auto &work:state->work)if(work->result.status==Status::Pending)return true;
        return false;
    }
private:
    Q_DISABLE_COPY(SpeedEditorOriginalDelivery)
    static constexpr int capacity=43*8;
    struct Work {
        std::shared_ptr<std::atomic_bool> eligible=std::make_shared<std::atomic_bool>(true);
        SourceRequest request;Preparation result{Status::Pending,{}};
    };
    struct State {Port port;QList<std::shared_ptr<Work>> work;QString failure;};
    std::shared_ptr<State> state;
    static bool same(const SourceRequest &prior,const Input &input,const Context &context,const Command &command) {
        const auto &old=prior.input;
        return old.epoch==input.epoch && old.pressSequence==input.pressSequence && old.wheelRevision==input.wheelRevision &&
            old.logicalKey==input.logicalKey && old.modifiers==input.modifiers && prior.context==context && prior.command.id==command.id;
    }
};
}
