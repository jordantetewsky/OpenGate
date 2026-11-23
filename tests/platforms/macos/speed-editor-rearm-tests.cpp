// SPDX-License-Identifier: MIT
#include <QTemporaryDir>
#include <QSaveFile>
#include <cstdio>
#include "../../../src/platforms/macos/speededitorinputprobe.h"
#include "speed-editor-report-fixture.h"

using namespace Unbound;
namespace {
unsigned forwarded=0;
void nativeReport(void *,IOReturn,void *,IOHIDReportType,std::uint32_t,unsigned char *,CFIndex) {++forwarded;}
class Probe final : public SpeedEditorInputProbe {
public:
    using SpeedEditorInputProbe::SpeedEditorInputProbe;
    unsigned acquisitions=0,releases=0;
protected:
    bool acquireSources() override {++acquisitions;return true;}
    bool sourcesPending() const override {return false;}
    void release() override {++releases;}
};
#if defined(__aarch64__)
void interruptedDial(void *) {
    auto &s=MacSpeedEditorEvents::state();s.capture.disarm();
    MacSpeedEditorEvents::prepareCapture();s.capture.arm();
}
#endif
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir files;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    int failures=0,checks=0;
    const auto check=[&](bool ok,const char *label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",label);}};
    SpeedEditorCaptureEpoch gate;
    const auto idle=gate.token();check(gate.arm(),"first epoch arms");
    const auto first=gate.token();
    {
        SpeedEditorCaptureEpoch::Writer writer(gate,first);check(bool(writer),"current writer admitted");
        gate.disarm();check(!gate.arm(),"cannot reset active writer's storage");
    }
    check(gate.arm(),"writer exit permits rearm");
    SpeedEditorCaptureEpoch::Writer stale(gate,first),inactive(gate,idle);
    check(!stale && !inactive,"old and idle callbacks cannot enter new capture");gate.disarm();

    namespace Events=MacSpeedEditorEvents;namespace Reports=MacSpeedEditorReports;
    namespace Operations=MacSpeedEditorOperationObservation;
    auto &events=Events::state();auto &raw=Reports::state();
    check(Events::prepareCapture() && Reports::prepareCapture(),"initial buffers prepare");
    events.capture.arm();Reports::arm();
    const auto oldEvent=events.capture.token(),oldReport=raw.capture.token();
    Events::record({});
    events.capture.disarm();Reports::disarm();
    check(Events::prepareCapture() && Reports::prepareCapture(),"idle buffers reusable");
    events.capture.arm();Reports::arm();
    std::array<unsigned char,13> bytes{{4,34}};
    Events::record({},oldEvent);
    Reports::record(nullptr,0,kIOHIDReportTypeInput,4,bytes.data(),bytes.size(),oldReport);
    check(events.next==0 && Reports::stats().callbacks==0,"stale epochs cannot write either reset recorder");
#if defined(__aarch64__)
    events.originalDial=reinterpret_cast<std::uintptr_t>(&interruptedDial);
    std::array<unsigned char,32> payload{};OpenGateSpeedEditorDialEntry(payload.data());
    check(events.next==0,"native dial returning after rearm cannot emit old end into new capture");
#endif
    events.capture.disarm();Reports::disarm();

    std::array<unsigned char,0x289> nativeContext{};
    auto *reportContext=SpeedEditorNativeReportTests::publish(nativeContext.data(),&nativeReport);
    Probe probe(nullptr,files.path());
    const auto logs=[&] {
        flushDiagnostics();QFile f(files.path()+"/events.jsonl");
        return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();
    };
    const auto request=[&](const char *operation,int occurrence) {
        QSaveFile f(files.path()+"/speed-editor-input-trace.json");
        const QJsonObject value{{"pid",QCoreApplication::applicationPid()},{"session",diagnosticSessionId()},
            {"operation",operation},{"seconds",900},{"request_id",QUuid::createUuid().toString()}};
        check(f.open(QIODevice::WriteOnly),"request opens");f.write(QJsonDocument(value).toJson());check(f.commit(),"request commits");
        QEventLoop loop;QTimer poll,deadline;poll.setInterval(10);deadline.setSingleShot(true);
        const QByteArray event=QByteArray("input-trace.")+(QByteArray(operation)=="start"?"started":"finished");
        QObject::connect(&poll,&QTimer::timeout,&loop,[&]{if(logs().count(event)>=occurrence)loop.quit();});
        QObject::connect(&deadline,&QTimer::timeout,&loop,&QEventLoop::quit);
        poll.start();deadline.start(3000);loop.exec();
        check(logs().count(event)==occurrence,"real request watcher completes requested lifecycle transition");
    };
    for(int run=1;run<=2;++run) {
        request("start",run);
        check(events.capture.token() && raw.capture.token() && Operations::state().capture.token(),
            "input and operation recorders armed by the same coordinator");
        bytes[1]=34;OpenGateSpeedEditorRawReport(reportContext,0,nullptr,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
        bytes[1]=0;OpenGateSpeedEditorRawReport(reportContext,0,nullptr,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
        Events::Event e;e.key=34;e.origin=Events::Origin::Press;Events::record(e);
        Operations::Event operation;operation.window.selector=307;operation.window.value=19;
        operation.window.complete=true;operation.window.completion=Operations::Completion::NextRead;
        Operations::record(operation,Operations::state().capture.token());
        request("stop",run);
        check(events.capture.idle() && raw.capture.idle() && Operations::state().capture.idle(),
            "stop settles all recorders before rearming");
        OpenGateSpeedEditorRawReport(reportContext,0,nullptr,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
    }
    check(forwarded==6,"same installed raw callback forwards exactly once during and between captures");
    check(probe.acquisitions==2 && probe.releases==2,"same coordinator reacquires and restores each run");
    const auto artifacts=QDir(files.path()).entryList({"speed-editor-native-*.jsonl"},QDir::Files);
    check(artifacts.size()==2,"same Resolve session produces distinct immutable capture files");
    for(const auto &name:artifacts) {
        QFile f(files.path()+"/"+name);check(f.open(QIODevice::ReadOnly),"artifact readable");
        const auto data=f.readAll();unsigned reports=0,samples=0,operations=0;bool completed=false,firstDown=false;
        quint64 startTicks=0,stopTicks=0,finishTicks=0;
        for(const auto &line:data.split('\n')) {
            const auto value=QJsonDocument::fromJson(line).object();const auto event=value["event"].toString();
            const auto clock=value["clock_sync"].toObject();
            if(event.endsWith(".started"))startTicks=clock["ticks_after"].toString().toULongLong();
            if(event.endsWith(".stopped"))stopTicks=clock["ticks_before"].toString().toULongLong();
            if(event.endsWith(".finished"))finishTicks=clock["ticks_after"].toString().toULongLong();
            if(event.endsWith(".raw-sample")) {
                if(!reports)firstDown=value["index"].toInt()==0 && value["decoded"].toArray()[0].toObject()["down"].toArray()==QJsonArray{34};
                ++reports;
            }
            if(event.endsWith(".sample"))++samples;
            if(event.endsWith(".operation-sample") && value["selector"].toInt()==307 && value["windowComplete"].toBool())++operations;
            if(event.endsWith(".finished")) {
                const auto native=value["native_operations"].toObject();
                completed=value["raw_samples"].toInt()==2 && value["samples"].toInt()==1 && value["raw_button_drops"].toInt()==0 &&
                    native["records"].toInt()==1 && native["drained"].toInt()==1 && native["drops"].toInt()==0;
            }
        }
        check(reports==2 && samples==1 && operations==1 && completed && firstDown,
            "each artifact retains input and operation evidence with fresh counters and decoder history");
        check(startTicks && startTicks<=stopTicks && stopTicks<=finishTicks,
            "capture records ordered clock anchors and distinguishes stop from final drain");
    }
    std::printf("capture rearm: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
