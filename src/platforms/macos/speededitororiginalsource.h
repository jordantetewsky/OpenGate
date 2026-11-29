// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/speededitororiginaldelivery.h"
#include "../../core/speededitorinputtranslation.h"
#include "speededitorreportrouting.h"
#include "speededitornativetransportlease.h"
#include <QTimer>
#include <optional>

namespace Unbound {
// Coordinates source preparation with exact native processing receipts. Existing
// report routing alone owns physical validity and provisional/persistent mode.
class SpeedEditorOriginalSource {
public:
    using Delivery=SpeedEditorOriginalDelivery;
    using Result=Delivery::Result;using Request=Delivery::SourceRequest;using Completion=Delivery::Completion;
    using Routing=SpeedEditorReportRouting;
    using Handle=MacSpeedEditorNativeTransport::Handle;
    using Event=SpeedEditorReportFilter::Event;
    using Eligibility=MacSpeedEditorNativeTransport::Eligibility;
    struct Api {
        MacSpeedEditorNativeTransport::Broker *broker=nullptr;
        std::function<Result()> acquire;
        std::function<void()> release;
        std::function<Routing::SourceResult(const Event &,Eligibility,bool,Handle,Routing::AroundSetter,Routing::SourceCompletion,Eligibility)> request;
        std::function<Routing::SourceResult(const Event &,const Eligibility &,bool,Handle)> commit;
        std::function<Routing::SourceResult(std::uint64_t,Handle,Routing::SourceCompletion)> cancel;
    };
    explicit SpeedEditorOriginalSource(Api api=production()):state(std::make_shared<State>(std::move(api))) {}
    SpeedEditorOriginalSource(const SpeedEditorOriginalSource &)=delete;
    SpeedEditorOriginalSource &operator=(const SpeedEditorOriginalSource &)=delete;
    ~SpeedEditorOriginalSource() {state->active=false;cancelPending();}
    // Called before releasing the report registration so rollback can still be
    // scheduled on its retained HID loop. The adapter remains reusable.
    void cancelPending() {
        const auto s=state;
        for(const auto &work:s->work) {
            s->api.broker->cancel(work->handle,"native-source-owner-retired");
            cancel(s,work);work->completion={};
        }
        pump(s);
    }
    bool pending() const {return !state->work.isEmpty();}
    Result prepare(const Request &request,Completion completion) {
        const auto s=state;
        if(!MacSpeedEditorOperationReader::guiThread() || !s->active || !completion || !request.eligible || !request.eligible->load())
            return {false,"native-source-request-retired"};
        if(!s->api.broker || !s->api.acquire || !s->api.release || !s->api.request || !s->api.commit || !s->api.cancel)
            return {false,"native-source-api-unavailable"};
        pump(s);
        if(!s->active)return {false,"native-source-owner-retired"};
        for(const auto &work:s->work)if(work->event.deviceGeneration==request.input.device)
            return {false,"native-source-device-preparation-pending"};
        if(s->work.size()>=128)return {false,"native-source-preparation-capacity"};
        if(!s->acquired) {
            const auto result=s->api.acquire();if(!result.ok)return result;s->acquired=true;
        }
        const auto handle=s->api.broker->reserve(request.eligible);
        if(!handle)return {false,"native-source-correspondence-capacity"};
        const auto work=std::make_shared<Work>();
        work->handle=handle;work->event=SpeedEditorInputTranslation::event(request.input);
        work->eligible=request.eligible;work->requiresHeld=request.requiresHeld;work->completion=std::move(completion);
        s->work.append(work);
        const auto around=[s,work](const Routing::Source &source,std::function<Routing::ModeResult()> setter,Eligibility lease,MacSpeedEditorNativeModeIntent::Snapshot intent)->Routing::ModeResult {
            using namespace MacSpeedEditorNativeNodeOwnership;
            if(!s->active.load() || !work->jobEligible->load() || !work->eligible->load() || !source.current() || intent.generation!=source.generation ||
                !s->api.broker->bindLease(work->handle,std::move(lease),intent,reinterpret_cast<std::uintptr_t>(source.context)))
                return {false,false,{},"native-source-retired-before-setter"};
            SourceScope scope(work->handle,reinterpret_cast<std::uintptr_t>(source.context));
            if(!scope)return {false,false,{},"native-source-setter-reentered"};
            Routing::ModeResult result;
            try {result=setter();}catch(...) {
                s->api.broker->modeFinished(work->handle,false,Emission::Failed,"native-source-setter-exception");
                work->modeRecorded.store(true);throw;
            }
            s->api.broker->modeFinished(work->handle,result.ok,scope.emission(),*scope.failure()?scope.failure():result.reason);
            work->modeRecorded.store(true);return result;
        };
        const auto finished=[s,work](Routing::SourceResult result) {
            if(!work->modeRecorded.exchange(true))s->api.broker->modeFinished(work->handle,false,
                MacSpeedEditorNativeNodeOwnership::Emission::Failed,result.reason);
        };
        Routing::SourceResult accepted;bool schedulingThrew=false;
        try {accepted=s->api.request(work->event,work->eligible,work->requiresHeld,handle,around,finished,work->jobEligible);}
        catch(...) {schedulingThrew=true;accepted={false,"native-source-scheduling-exception"};}
        if(!accepted.ok) {
            if(schedulingThrew) {
                // A throwing scheduler has not acknowledged that a callback can
                // no longer execute. Keep the failed ticket until its actual
                // completion/retirement, even if the caller rejects preparation.
                s->api.broker->cancel(handle,accepted.reason);
            } else {
                s->api.broker->modeFinished(handle,false,MacSpeedEditorNativeNodeOwnership::Emission::Failed,accepted.reason);
                work->modeRecorded.store(true);
            }
            work->completion={};
            cancel(s,work);pump(s);
            return {false,QString::fromLatin1(accepted.reason)};
        }
        ensureTimer(s);return {true,{}};
    }
    QString failure() const {return state->failure;}
    static Api production() {
        const auto lease=std::make_shared<MacSpeedEditorNativeTransport::Lease>();
        Api api;api.broker=&MacSpeedEditorNativeTransport::broker();
        api.acquire=[lease] {const auto result=lease->acquire();return Result{result.ok,QString::fromLatin1(result.reason)};};
        api.release=[lease]{lease->release();};
        api.request=[](const Event &event,Eligibility eligible,bool held,Handle handle,Routing::AroundSetter around,Routing::SourceCompletion completion,Eligibility jobEligible) {
            return Routing::requestNativeJog(event,std::move(eligible),held,handle,std::move(around),std::move(completion),std::move(jobEligible));
        };
        api.commit=[](const Event &event,const Eligibility &eligible,bool held,Handle handle) {
            return Routing::commitNativeJog(event,eligible,held,handle);
        };
        api.cancel=[](std::uint64_t generation,Handle handle,Routing::SourceCompletion completed){return Routing::cancelNativeJog(generation,handle,std::move(completed));};
        return api;
    }
private:
    struct Work {
        Handle handle=0;Event event;Eligibility eligible;bool requiresHeld=false;
        std::shared_ptr<std::atomic_bool> jobEligible=std::make_shared<std::atomic_bool>(true);
        Completion completion;bool cancelIssued=false,cleanupReported=false;std::atomic_bool modeRecorded{false};
        std::atomic<unsigned> cleanupPhase{0};Result cleanupResult;std::optional<Result> result;
    };
    struct State {
        explicit State(Api api):api(std::move(api)){}
        ~State(){if(acquired)api.release();}
        Api api;std::atomic_bool active{true};bool acquired=false,pumping=false;QList<std::shared_ptr<Work>> work;QPointer<QTimer> timer;QString failure;
    };
    std::shared_ptr<State> state;
    static bool cleanupComplete(const std::shared_ptr<Work> &work) {
        return !work->cancelIssued || work->cleanupPhase.load(std::memory_order_acquire)==2;
    }
    static void cancel(const std::shared_ptr<State> &s,const std::shared_ptr<Work> &work) {
        if(work->cancelIssued)return;work->cancelIssued=true;work->jobEligible->store(false);
        const auto completed=[work](Routing::SourceResult result) {
            unsigned pending=0;if(!work->cleanupPhase.compare_exchange_strong(pending,1))return;
            work->cleanupResult={result.ok,QString::fromLatin1(result.reason)};
            work->cleanupPhase.store(2,std::memory_order_release);
        };
        Routing::SourceResult scheduled;
        try {scheduled=s->api.cancel(work->event.deviceGeneration,work->handle,completed);}
        catch(...) {scheduled={false,"native-source-cleanup-scheduling-exception"};}
        if(!scheduled.ok)completed(scheduled);
    }
    static void ensureTimer(const std::shared_ptr<State> &s) {
        if(s->timer || s->work.isEmpty())return;
        auto *timer=new QTimer(QCoreApplication::instance());s->timer=timer;
        timer->setInterval(5); // Receipt draining only; native detector owns all gesture timing.
        QObject::connect(timer,&QTimer::timeout,timer,[s]{pump(s);});timer->start();
    }
    static void pump(const std::shared_ptr<State> &s) {
        if(s->pumping || !s->api.broker)return;
        s->pumping=true;struct Exit{State &s;~Exit(){s.pumping=false;}}exit{*s};
        // A completion may destroy/reenter the runtime; remove finished metadata
        // before calling it and retain this State through every callback.
        const auto works=s->work;
        for(const auto &work:works) {
            if(!work->eligible->load()) {s->api.broker->cancel(work->handle);cancel(s,work);}
            for(const auto &result:s->api.broker->take(work->handle)) {
                Result delivered{result.ok,QString::fromLatin1(result.reason)};
                if(delivered.ok && s->active) {
                    const auto committed=s->api.commit(work->event,work->eligible,work->requiresHeld,work->handle);
                    delivered={committed.ok,QString::fromLatin1(committed.reason)};
                } else delivered.ok=false;
                work->result=std::move(delivered);
                if(!work->result->ok)cancel(s,work);
            }
            const bool cleaned=cleanupComplete(work);
            if(work->cancelIssued && cleaned && !work->cleanupReported) {
                work->cleanupReported=true;
                if(!work->cleanupResult.ok) {
                    s->failure=work->cleanupResult.reason;
                    qWarning("OpenGate Speed Editor native source cleanup unavailable: %s",qPrintable(s->failure));
                    if(work->result)work->result=Result{false,s->failure};
                }
            }
            if(work->result && cleaned) {
                if(work->cancelIssued && !work->cleanupResult.ok)work->result=Result{false,work->cleanupResult.reason};
                auto completion=std::move(work->completion);work->completion={};
                if(!s->api.broker->pending(work->handle))s->work.removeAll(work);
                if(s->active && completion)completion(*work->result);
            }
            if(!s->api.broker->pending(work->handle) && cleaned)s->work.removeAll(work);
        }
        if(s->work.isEmpty() && s->timer){s->timer->stop();s->timer->deleteLater();s->timer=nullptr;}
        else ensureTimer(s);
    }
};
}
