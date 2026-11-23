// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include "speededitorinputlease.h"
#include "speededitorreportlease.h"
#include "speededitorreportstream.h"
#include "speededitoroperationlease.h"
#include "../../core/nativecommanddispatch.h"
#include "../../core/speededitortracefile.h"
#include <QFileSystemWatcher>
#include <QJsonArray>
#include <QElapsedTimer>
#include <QDateTime>

namespace Unbound {
// Owns an explicitly requested, bounded, observation-only native input trace.
// Never edits profiles, suppresses input, changes modes, or executes commands.
class SpeedEditorInputProbe : public QObject {
public:
    explicit SpeedEditorInputProbe(QObject *owner,const QString &directory)
        : QObject(owner),requestPath(directory+"/speed-editor-input-trace.json") {
        QDir().mkpath(directory);
        watcher.addPath(directory);
        connect(&watcher,&QFileSystemWatcher::directoryChanged,this,[this]{consume();});
        connect(&watcher,&QFileSystemWatcher::fileChanged,this,[this]{consume();});
        connect(&timer,&QTimer::timeout,this,[this]{tick();});
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{stop("application-quit");});
        timer.setInterval(100);
        consume();
    }
    ~SpeedEditorInputProbe() override {stop("probe-destroyed");}
private:
    QFileSystemWatcher watcher;
    QTimer timer;
    QElapsedTimer elapsed;
    QString requestPath,lastRequest;
    SpeedEditorTraceFile trace;
    SpeedEditorInputLease lease;
    SpeedEditorReportLease reportLease;
    SpeedEditorOperationLease operationLease;
    SpeedEditorReportStream reportStream;
    QHash<quintptr,int> devices,threads;
    int duration=0,cleanupAttempts=0;
    unsigned consumed=0;
    bool active=false,finishing=false;
    std::uint64_t announcedRegistrations=0;
    bool announcedReports=false;

    static QJsonObject clockSync() {
        const auto before=mach_absolute_time();
        const auto unixMs=QDateTime::currentMSecsSinceEpoch();
        const auto after=mach_absolute_time();
        return {{"ticks_before",QString::number(before)},{"ticks_after",QString::number(after)},
            {"unix_ms",double(unixMs)}};
    }

    void report(const QString &event,QJsonObject values={}) {
        values.insert("observation_only",true);
        if(trace.isOpen())trace.append(event,values);
        // Keep the complete sample stream outside rotating application logs.
        if(event!="sample" && event!="raw-sample" && event!="operation-sample")logEvent("speed-editor.input-trace."+event,values);
    }
    void consume() {
        if(QFile::exists(requestPath) && !watcher.files().contains(requestPath))watcher.addPath(requestPath);
        QFile file(requestPath);
        if(!file.open(QIODevice::ReadOnly) || file.size()>1024)return;
        const auto bytes=file.readAll();
        const auto request=QJsonDocument::fromJson(bytes).object();
        // Both process and fresh diagnostic-session identity are required. A
        // request left on disk can never arm a subsequent Resolve session.
        if(request.value("pid").toDouble()!=QCoreApplication::applicationPid() ||
           request.value("session").toString()!=diagnosticSessionId())return;
        const auto digest=QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
        if(digest==lastRequest)return;
        lastRequest=digest;
        const auto operation=request.value("operation").toString();
        if(operation=="stop"){stop("requested");return;}
        if(operation!="start")return;
        const auto seconds=request.value("seconds").toInt();
        if(seconds<5 || seconds>900){report("rejected",{{"reason","duration-must-be-5-to-900-seconds"}});return;}
        start(seconds);
    }
    void inspectZoom() {
        NativeCommandDispatch dispatch([]{return MacNativeImageVerification::supportedImage().valid;});
        for(const auto id:{"viewZoomSubZoomOut","viewZoomSubZoomIn"}) {
            const auto result=dispatch.inspect({QString::fromLatin1(id),QString::fromLatin1(id),{{},"Application"}});
            QJsonArray candidates;
            for(const auto &c:result.candidates)candidates.append(QJsonObject{
                {"class",c.actionClass},{"name",c.actionName},{"menu_class",c.menuClass},{"menu_name",c.menuName},
                {"owner_class",c.ownerClass},{"owner_name",c.ownerName},{"enabled",c.enabled},
                {"native",c.native},{"member",c.member},{"rejection",c.rejection}});
            report("command",{{"id",id},{"status",NativeCommandDispatch::statusName(result.status)},
                {"reason",result.reason},{"candidates",candidates},{"candidate_count",result.candidateCount},
                {"truncated",result.diagnosticsTruncated},{"invoked",false}});
        }
    }
protected:
    // Hardware ownership boundary; the coordinator retains the complete capture
    // lifecycle, request watcher, buffers, and artifacts in host-independent tests.
    virtual bool acquireSources() {
        const auto native=lease.acquire();
        if(!native.ok) {
            report("rejected",{{"reason",native.reason},{"status",int(native.status)},{"mach_error",int(native.error)}});return false;
        }
        const auto raw=reportLease.acquire();
        if(!raw.ok) {
            report("rejected",{{"reason",raw.reason},{"status",int(raw.status)},{"mach_error",int(raw.error)}});return false;
        }
        const auto operations=operationLease.acquire();
        if(!operations.ok) {
            report("rejected",{{"reason",operations.reason},{"status",int(operations.status)},
                {"mach_error",int(operations.error)}});return false;
        }
        return true;
    }
    virtual bool sourcesPending() const {return lease.pending() || reportLease.pending() || operationLease.pending();}
private:
    void start(int seconds) {
        using namespace MacSpeedEditorEvents;
        if(active || finishing || sourcesPending()){report("rejected",{{"reason","trace-already-active-or-cleaning-up"}});return;}
        trace.close();
        const auto captureId=QUuid::createUuid().toString(QUuid::WithoutBraces);
        if(!trace.open(QFileInfo(requestPath).absolutePath(),diagnosticSessionId()+"-"+captureId)) {
            report("rejected",{{"reason","trace-file-unavailable"}});return;
        }
        cleanupAttempts=0;
        if(!acquireSources()) {stop("lease-failed");return;}
        auto &s=state();
        if(!prepareCapture() || !MacSpeedEditorReports::prepareCapture() || !MacSpeedEditorOperationObservation::prepareCapture()) {
            report("rejected",{{"reason","previous-capture-not-drained"}});stop("buffers-busy");return;
        }
        reportStream.reset();consumed=0;devices.clear();threads.clear();announcedReports=false;
        announcedRegistrations=MacSpeedEditorReports::stats().registrations;
        if(!s.capture.arm() || !MacSpeedEditorReports::arm() || !MacSpeedEditorOperationObservation::arm()) {
            report("rejected",{{"reason","capture-admission-busy"}});stop("admission-failed");return;
        }
        duration=seconds*1000;elapsed.start();active=true;timer.start();
        mach_timebase_info_data_t timebase{};mach_timebase_info(&timebase);
        report("started",{{"seconds",seconds},{"capacity",int(s.entries.size())},{"dial_capacity",int(State::dialCapacity)},
            {"routing_policy_unchanged",true},{"trace_path",trace.path()},
            {"raw_reports","awaiting-input"},{"capture_id",captureId},
            {"operation_observation","native-detector-and-consumer-windows"},
            {"session",diagnosticSessionId()},{"pid",QCoreApplication::applicationPid()},
            {"build",QStringLiteral(UNBOUND_BUILD_ID)},
            {"clock_sync",clockSync()},
            {"gui_thread",ordinal(threads,reinterpret_cast<std::uintptr_t>(pthread_self()))},
            {"tick_numerator",int(timebase.numer)},{"tick_denominator",int(timebase.denom)}});
        inspectZoom();
        trace.flush();
    }
protected:
    virtual void release() {
        for(const auto &result:operationLease.release())if(result.attempted)
            report("lease-release",{{"slot",result.slot},{"status",int(result.status)},
                {"mach_error",int(result.error)},{"restored",result.restored},{"lease_retained",result.retained},
                {"protection_repair_pending",result.protectionPending}});
        if(reportLease.pending()) {
            const auto result=reportLease.release();
            report("lease-release",{{"slot","raw-report-registration"},{"status",int(result.status)},
                {"mach_error",int(result.error)},{"restored",result.exchanged},{"lease_retained",reportLease.pending()}});
        }
        for(const auto &result:lease.release())if(result.attempted)
            report("lease-release",{{"slot",result.slot},{"status",int(result.status)},{"mach_error",int(result.error)},
                {"restored",result.restored},{"lease_retained",result.retained},
                {"protection_repair_pending",result.protectionPending}});
    }
private:
    void stop(const char *reason) {
        const auto stoppedClock=active?clockSync():QJsonObject{};
        MacSpeedEditorReports::disarm();
        MacSpeedEditorEvents::state().capture.disarm();
        MacSpeedEditorOperationObservation::disarm();
        const bool wasActive=active;active=false;
        release();
        if(wasActive) {
            finishing=true;report("stopped",{{"reason",reason},{"clock_sync",stoppedClock}});inspectZoom();
        }
        drain();
        if(trace.isOpen())trace.flush();
        if(finishing || sourcesPending())timer.start();
        else {timer.stop();trace.close();}
    }
    static int ordinal(QHash<quintptr,int> &map,std::uintptr_t value) {
        if(!value)return 0;
        auto found=map.constFind(quintptr(value));
        if(found!=map.cend())return found.value();
        const auto id=map.size()+1;map.insert(quintptr(value),id);return id;
    }
    void drain() {
        for(const auto &value:MacSpeedEditorOperationObservation::drain())report("operation-sample",value);
        for(const auto &value:reportStream.drain([this](std::uintptr_t device){return ordinal(devices,device);}))
            report("raw-sample",value);
        const auto raw=MacSpeedEditorReports::stats();
        if(raw.registrations!=announcedRegistrations) {
            announcedRegistrations=raw.registrations;
            report("device-registered",{{"registrations",double(raw.registrations)}});
        }
        if(raw.callbacks && !announcedReports) {
            announcedReports=true;report("reports-received",{{"callbacks",double(raw.callbacks)}});
        }
        auto &s=MacSpeedEditorEvents::state();
        while(consumed<s.entries.size() && s.entries[consumed].ready.load(std::memory_order_acquire)) {
            const auto &e=s.entries[consumed].event;
            report("sample",{{"index",int(consumed++)},{"ticks",QString::number(e.ticks)},
                {"thread",ordinal(threads,e.thread)},{"device",ordinal(devices,e.device)},
                {"origin",MacSpeedEditorEvents::name(e.origin)},{"selector",e.selector},{"value",e.value},
                {"key",e.key},{"coalesce",e.coalesce},{"mode",e.mode},{"held",e.held},{"held_owner",e.heldOwner},
                {"pressed",double(e.pressed)},{"movement",e.movement},{"state_readable",e.stateReadable}});
        }
        if(finishing && !s.capture.inFlight() &&
           !MacSpeedEditorOperationObservation::inFlight() && !MacSpeedEditorOperationObservation::unread() &&
           !raw.writers && reportStream.count()>=raw.recorded &&
           consumed>=qMin<unsigned>(s.next.load(std::memory_order_acquire),unsigned(s.entries.size()))) {
            finishing=false;report("finished",{{"samples",int(consumed)},
                {"clock_sync",clockSync()},
                {"native_operations",MacSpeedEditorOperationObservation::stats()},
                {"raw_registrations",double(raw.registrations)},{"raw_callbacks",double(raw.callbacks)},
                {"raw_samples",double(reportStream.count())},{"raw_button_drops",double(raw.buttonDrops)},
                {"raw_dial_drops",double(raw.dialDrops)},{"raw_oversize",double(raw.oversize)},
                {"raw_copy_failures",double(raw.copyFailures)},{"raw_errors",double(reportStream.errorCount())},
                {"overflow",s.next.load(std::memory_order_relaxed)>s.entries.size()},
                {"dial_samples_dropped",double(s.dialSeen.load()>MacSpeedEditorEvents::State::dialCapacity?
                    s.dialSeen.load()-MacSpeedEditorEvents::State::dialCapacity:0)}});
        }
    }
    void tick() {
        drain();
        if(trace.isOpen() && !trace.flush() && active) {
            report("storage-error",{{"reason","trace-file-write-failed"}});stop("trace-file-write-failed");
        }
        if(active && elapsed.elapsed()>=duration)stop("duration-limit");
        if(!active) {
            if(cleanupAttempts<3) {
                ++cleanupAttempts;release();
            }
            const bool pending=sourcesPending();
            if(!finishing && (!pending || cleanupAttempts>=3)) {
                timer.stop();
                if(pending)report("cleanup-blocked",{{"callback_code_pinned",true},{"input_forwarded",true}});
                trace.close();
            }
        }
    }
};
} // namespace Unbound
