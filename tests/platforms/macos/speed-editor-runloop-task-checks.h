// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/speededitorrunlooptasks.h"
#include <vector>
#include <condition_variable>
#include <thread>
#include <chrono>

template<class Check> void speedEditorRunLoopTaskChecks(Check check) {
    using Tasks=Unbound::SpeedEditorRunLoopTasks;
    std::vector<Tasks::Task> work;unsigned invoked=0,canceled=0;
    Tasks tasks([&](std::uintptr_t loop,Tasks::Task task)->Tasks::Task {
        check(loop==17,"source scheduler preserves requested runloop identity");work.push_back(std::move(task));
        return [&]{++canceled;};
    });
    for(int i=0;i<64;++i)check(tasks.enqueue(17,[&]{++invoked;}),"bounded source scheduler accepts available task slot");
    check(!tasks.enqueue(17,[&]{++invoked;}),"source task capacity rejects overflow without dispatch");
    const auto retire=tasks.retire();
    check(canceled==0,"retirement detaches cancellation for execution outside broker locks");retire();
    check(canceled==64,"retirement cancels each retained source once");
    for(const auto &task:work)task();
    check(invoked==0,"copied callbacks cannot execute retired task generations");
    check(tasks.enqueue(17,[&]{++invoked;}),"retired task slots accept new work");
    work.front()();check(invoked==0,"stale slot callback cannot run its successor");
    work.back()();check(invoked==1 && canceled==65,"completed source work releases its retained scheduler handle");
    unsigned immediate=0,released=0;
    Tasks race([&](std::uintptr_t,Tasks::Task task)->Tasks::Task {task();return [&]{++released;};});
    for(int i=0;i<65;++i)check(race.enqueue(17,[&]{++immediate;}),"completion during schedule return does not leak bounded slot");
    check(immediate==65 && released==65,"schedule-return race cancels each completed retained handle once");
    std::vector<Tasks::Task> saturated;bool cleanupAccepted=false;
    Tasks cleanup([&](std::uintptr_t,Tasks::Task task)->Tasks::Task {saturated.push_back(std::move(task));return []{};});
    cleanup.enqueue(17,[]{},[&]{cleanupAccepted=cleanup.enqueue(17,[]{});});
    for(int i=1;i<64;++i)cleanup.enqueue(17,[]{});
    const auto first=saturated.front();first();
    check(cleanupAccepted,"completion can schedule cleanup when all other source task slots are occupied");
    unsigned nativeRuns=0;
    auto canceledSource=Tasks::defer(reinterpret_cast<std::uintptr_t>(CFRunLoopGetCurrent()),[&]{++nativeRuns;});
    check(bool(canceledSource) && nativeRuns==0,"real retained CF source defers execution");
    canceledSource();canceledSource={};CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,true);
    check(nativeRuns==0,"real CF source cancellation prevents dispatch after handle release");
    auto liveSource=Tasks::defer(reinterpret_cast<std::uintptr_t>(CFRunLoopGetCurrent()),[&]{++nativeRuns;});
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,true);liveSource={};
    check(nativeRuns==1,"extracted adoption scheduler runs real CF source once and releases retained handle");
    std::vector<Tasks::Task> pending;unsigned queuedDone=0;
    Tasks canceledQueue([&](std::uintptr_t,Tasks::Task task)->Tasks::Task {pending.push_back(std::move(task));return []{};});
    canceledQueue.enqueue(17,[&]{check(false,"canceled queued body must not execute");},[&]{++queuedDone;});
    const auto acknowledge=canceledQueue.retire();
    check(queuedDone==0,"queued cancellation acknowledgment is detached until broker lock is released");
    acknowledge();pending.front()();
    check(queuedDone==1,"canceled-before-start task completes exactly once even after late copied callback");
    std::mutex mutex;std::condition_variable changed;bool entered=false,release=false;
    std::atomic<unsigned> appended{0},runningDone{0};Tasks::Task running;
    Tasks concurrent([&](std::uintptr_t,Tasks::Task task)->Tasks::Task {running=std::move(task);return []{};});
    concurrent.enqueue(17,[&] {
        std::unique_lock<std::mutex> lock(mutex);entered=true;changed.notify_all();
        changed.wait_for(lock,std::chrono::seconds(2),[&]{return release;});++appended;
    },[&]{check(appended==1,"running native work completes only after its final possible queue append");++runningDone;});
    std::thread worker(running);
    {std::unique_lock<std::mutex> lock(mutex);changed.wait_for(lock,std::chrono::seconds(2),[&]{return entered;});}
    concurrent.cancel();check(runningDone==0,"retirement never acknowledges a still-running native body");
    {std::lock_guard<std::mutex> lock(mutex);release=true;}changed.notify_all();worker.join();
    check(runningDone==1,"retired running task acknowledges exactly once after actual completion");
    bool admitted=false;unsigned rejectedScheduled=0;
    Tasks admission([&](std::uintptr_t,Tasks::Task)->Tasks::Task {++rejectedScheduled;return []{};});
    check(!admission.enqueue(17,[]{},[]{},1,false,[&]{return admitted;}) && rejectedScheduled==0,
        "retirement admission is checked under the same task mutex as queued cancellation");
}
