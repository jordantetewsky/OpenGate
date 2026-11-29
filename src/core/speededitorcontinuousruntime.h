// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturerouter.h"
#include "speededitorruntimecommands.h"
#include <memory>

namespace Unbound {
// Owns a continuous command's input lease, not its native edit transaction.
// The platform session implements begin/update/native-release termination.
class SpeedEditorContinuousRuntime {
public:
    using Input=SpeedEditorGestureRouter::Input;
    using Context=SpeedEditorRuntimeCommands::Context;
    struct Result {bool ok=false,active=false;QString reason;};
    struct Port {
        std::function<bool(const QString &)> supports;
        std::function<Result(const QString &)> begin;
        std::function<Result(qint32,double)> update;
        std::function<Result()> finish;
        std::function<bool(const Input &)> current;
    };
    explicit SpeedEditorContinuousRuntime(Port port={}):state(std::make_shared<State>(std::move(port))) {}
    ~SpeedEditorContinuousRuntime(){cancel();}
    bool supports(const QString &id) const {return state->port.supports && state->port.supports(id);}
    bool pending() const {return state->active || state->busy;}
    QString failure() const {return state->failure;}
    void reconcile(const Context &context,bool blocked=false) {
        const auto s=state;
        if(s->active && (s->cancelRequested || blocked || context!=s->context || !s->port.current || !s->port.current(s->source)))cancel();
    }
    Result begin(const QString &id,const Input &source,const Context &context) {
        const auto s=state;
        if(s->busy)return {false,s->active,"native-operation-reentrant"};
        if(!supports(id) || !s->port.begin || !s->port.update || !s->port.finish ||
           !s->port.current || !s->port.current(source))return {false,s->active,"native-operation-input-unavailable"};
        if(s->active && !s->cancelRequested && s->failure.isEmpty() && s->id==id && s->source.token==source.token && s->source.epoch==source.epoch &&
           s->source.device==source.device && s->source.pressSequence==source.pressSequence &&
           s->source.wheelRevision==source.wheelRevision && s->source.modifiers==source.modifiers && s->context==context)return {true,true,{}};
        if(s->active) {const auto ended=finish(s);if(ended.active)return ended;}
        s->id=id;s->source=source;s->context=context;s->busy=true;s->cancelRequested=false;
        auto result=s->port.begin(id);s->active=result.active;s->busy=false;
        s->failure=result.ok?QString():result.reason;
        if(!result.ok || s->cancelRequested || !s->port.current(source)) {
            // A failed begin may still own native cleanup. It cannot become an
            // executable operation merely because the next report has the same
            // source identity. Retain pending release and retry before any begin.
            const auto reason=!result.ok?result.reason:QStringLiteral("native-operation-source-retired");
            const auto ended=finish(s);return {false,ended.active,reason};
        }
        return result;
    }
    Result update(const QString &id,const Input &input,const Context &context) {
        const auto s=state;
        if(!input.wheelUnits)return {true,s->active,{}};
        auto result=begin(id,input,context);if(!result.ok || !result.active)return result;
        s->busy=true;result=s->port.update(input.wheelUnits,input.jogScale);s->active=result.active;s->busy=false;
        s->failure=result.ok?QString():result.reason;
        if(s->cancelRequested || !result.ok || !s->port.current(input)) {
            const auto ended=finish(s);if(ended.active)return ended;
        }
        return result;
    }
    Result cancel() {return finish(state);}
private:
    Q_DISABLE_COPY(SpeedEditorContinuousRuntime)
    struct State {
        explicit State(Port port):port(std::move(port)) {}
        Port port;Input source;Context context;QString id,failure;
        bool active=false,busy=false,cancelRequested=false;
    };
    std::shared_ptr<State> state;
    static Result finish(const std::shared_ptr<State> &s) {
        s->cancelRequested=true;
        if(s->busy)return {false,s->active,"native-operation-release-deferred"};
        if(!s->active)return {true,false,{}};
        s->busy=true;const auto result=s->port.finish();s->busy=false;s->active=result.active;
        s->failure=result.ok?QString():result.reason;
        return result;
    }
};
}
