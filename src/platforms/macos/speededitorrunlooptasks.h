// SPDX-License-Identifier: MIT
#pragma once
#include <CoreFoundation/CoreFoundation.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>

namespace Unbound {
// Retains native runloops for deferred work and bounds outstanding source tasks.
// Device identity, physical eligibility and native operations belong to callers.
class SpeedEditorRunLoopTasks {
public:
    using Address=std::uintptr_t;
    using Task=std::function<void()>;
    using Schedule=std::function<Task(Address,Task)>;
    explicit SpeedEditorRunLoopTasks(Schedule schedule=defer):state(std::make_shared<State>(std::move(schedule))) {}
    ~SpeedEditorRunLoopTasks(){cancel();}
    bool enqueue(Address loop,Task task,Task completed={},std::uint64_t group=0,bool cleanup=false,const std::function<bool()> &admit={}) {
        const auto s=state;const auto work=std::make_shared<Work>();
        work->task=std::move(task);work->completed=std::move(completed);
        std::size_t index=capacity;std::uint64_t token=0;
        {
            std::lock_guard<std::mutex> lock(s->mutex);
            if(admit && !admit())return false;
            for(std::size_t i=0;i<capacity;++i)if(!s->entries[i].token){index=i;break;}
            if(index==capacity)return false;
            token=++s->sequence;s->entries[index].token=token;s->entries[index].work=work;
            s->entries[index].group=group;s->entries[index].cleanup=cleanup;
        }
        auto cancelTask=s->schedule(loop,[s,index,token,work] {
            {
                std::lock_guard<std::mutex> lock(s->mutex);
                if(s->entries[index].token!=token || work->phase!=Phase::Queued)return;
                work->phase=Phase::Running;
            }
            struct Finish {std::shared_ptr<State> s;std::shared_ptr<Work> work;std::size_t index;std::uint64_t token;
                ~Finish(){finish(s,index,token);complete(work);}} finish{s,work,index,token};
            work->task();
        });
        bool accepted=bool(cancelTask);
        if(accepted) {
            std::lock_guard<std::mutex> lock(s->mutex);
            if(s->entries[index].token==token)s->entries[index].cancel.swap(cancelTask);
        } else {
            // Retirement may have acknowledged the request while the scheduler
            // was returning. That already-completed request remains accepted.
            auto queued=Phase::Queued;
            accepted=!work->phase.compare_exchange_strong(queued,Phase::Done);
            finish(s,index,token);
        }
        if(cancelTask)cancelTask();
        return accepted;
    }
    void cancel() {const auto release=retire();release();}
    Task retire(const std::function<bool(std::uint64_t,bool)> &select={}) {
        const auto s=state;std::array<Task,capacity> tasks;std::array<std::shared_ptr<Work>,capacity> retired;
        {
            std::lock_guard<std::mutex> lock(s->mutex);
            for(std::size_t i=0;i<capacity;++i) {
                auto &entry=s->entries[i];auto queued=Phase::Queued;
                if(select && !select(entry.group,entry.cleanup))continue;
                if(entry.work) {
                    if(!entry.work->phase.compare_exchange_strong(queued,Phase::Retired))continue;
                    retired[i]=entry.work;
                }
                entry.token=0;entry.work.reset();tasks[i].swap(entry.cancel);
            }
        }
        // Never acknowledge running work here: it can still append a native
        // command. Its own completion runs only after the actual body returns.
        return [tasks=std::move(tasks),retired=std::move(retired)] {
            for(const auto &task:tasks)if(task)task();
            for(const auto &work:retired)if(work)complete(work);
        };
    }
    // A CF source retains the loop and always defers; cancellation never invokes
    // the task. This is also the existing-device adoption scheduling mechanism.
    static Task defer(Address address,Task task) {
        if(!address || !task)return {};
        struct Handle {
            CFRunLoopRef loop;CFRunLoopSourceRef source=nullptr;
            ~Handle(){if(source){CFRunLoopSourceInvalidate(source);CFRelease(source);}CFRelease(loop);}
        };
        struct Work {CFRunLoopSourceRef source=nullptr;Task task;};
        const auto loop=reinterpret_cast<CFRunLoopRef>(address);CFRetain(loop);
        auto handle=std::make_shared<Handle>();handle->loop=loop;
        auto work=new Work{nullptr,std::move(task)};
        CFRunLoopSourceContext context{};context.info=work;
        context.release=[](const void *info){delete static_cast<const Work *>(info);};
        context.perform=[](void *info) {
            auto work=static_cast<Work *>(info);const auto source=work->source;
            CFRetain(source);CFRunLoopSourceInvalidate(source);
            work->task();CFRelease(source);
        };
        const auto source=CFRunLoopSourceCreate(kCFAllocatorDefault,0,&context);
        if(!source){delete work;return {};}
        work->source=source;handle->source=source;CFRunLoopAddSource(loop,source,kCFRunLoopDefaultMode);
        CFRunLoopSourceSignal(source);CFRunLoopWakeUp(loop);
        return [handle]{CFRunLoopSourceInvalidate(handle->source);};
    }
private:
    static constexpr std::size_t capacity=64;
    enum class Phase {Queued,Running,Retired,Done};
    struct Work {Task task,completed;std::atomic<Phase> phase{Phase::Queued};};
    struct Slot {std::uint64_t token=0,group=0;bool cleanup=false;Task cancel;std::shared_ptr<Work> work;};
    struct State {
        explicit State(Schedule schedule):schedule(std::move(schedule)){}
        Schedule schedule;std::mutex mutex;std::array<Slot,capacity> entries;std::uint64_t sequence=0;
    };
    std::shared_ptr<State> state;
    static void complete(const std::shared_ptr<Work> &work) {
        if(work->phase.exchange(Phase::Done)!=Phase::Done && work->completed)work->completed();
    }
    static void finish(const std::shared_ptr<State> &s,std::size_t index,std::uint64_t token) {
        Task cancelTask;
        {
            std::lock_guard<std::mutex> lock(s->mutex);
            if(s->entries[index].token==token){s->entries[index].token=0;s->entries[index].work.reset();cancelTask.swap(s->entries[index].cancel);}
        }
        if(cancelTask)cancelTask();
    }
};
}
