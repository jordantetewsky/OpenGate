// SPDX-License-Identifier: MIT
#include <QTemporaryDir>
#include <QSaveFile>
#include <cstdio>
#include "../../../src/platforms/macos/speededitorinputprobe.h"

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir files;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    int failures=0,checks=0;
    auto check=[&](bool ok,const char *label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",label);}};
    auto log=[&] {
        Unbound::flushDiagnostics();QFile file(files.path()+"/events.jsonl");
        return file.open(QIODevice::ReadOnly)?file.readAll():QByteArray();
    };
    auto write=[&](const QByteArray &bytes) {
        QSaveFile file(files.path()+"/speed-editor-input-trace.json");
        check(file.open(QIODevice::WriteOnly),"request opens");file.write(bytes);check(file.commit(),"request commits atomically");
    };
    QJsonObject request{{"pid",QCoreApplication::applicationPid()},{"session",Unbound::diagnosticSessionId()},
        {"operation","start"},{"seconds",10}};
    auto run=[&] {Unbound::SpeedEditorInputProbe probe(nullptr,files.path());};
    run();check(log().isEmpty(),"absent request has no side effects");
    auto invalid=request;invalid["pid"]=0;
    write(QJsonDocument(invalid).toJson());run();check(log().isEmpty(),"foreign process request ignored");
    invalid=request;invalid["session"]="previous-session";
    write(QJsonDocument(invalid).toJson());run();check(log().isEmpty(),"stale session request ignored even if PID reused");
    write(QByteArray(1025,'x'));run();check(log().isEmpty(),"oversized request rejected before parsing");
    write("not json");run();check(log().isEmpty(),"malformed request ignored");
    invalid=request;invalid["seconds"]=901;
    write(QJsonDocument(invalid).toJson());run();
    check(log().contains("duration-must-be-5-to-900-seconds"),"capture duration bounded");
    invalid=request;invalid["operation"]="stop";
    const auto beforeStop=log();write(QJsonDocument(invalid).toJson());run();
    check(log()==beforeStop,"stopping unarmed probe does not invent a completed capture");
    request["seconds"]=900;
    write(QJsonDocument(request).toJson());run();
    check(log().contains("unsupported-native-image"),"unrecognized host cannot install native hooks");
    check(log().count("duration-must-be-5-to-900-seconds")==1,"fifteen minutes reaches native-image admission");
    auto &state=Unbound::MacSpeedEditorEvents::state();
    check(!state.claimed.load() && !state.armed.load() && !state.originalEnqueue.load() && !state.originalDial.load(),
        "unsupported image leaves native slot targets and trace admission untouched");
    check(!log().contains("input-trace.started") && !log().contains("input-trace.sample") &&
          !log().contains("input-trace.command"),"guard failure cannot claim trace or native command evidence");
    // Exercise the actual file watcher while a single coordinator remains alive.
    invalid=request;invalid["operation"]="stop";write(QJsonDocument(invalid).toJson());
    Unbound::SpeedEditorInputProbe probe(nullptr,files.path());
    invalid=request;invalid["seconds"]=4;write(QJsonDocument(invalid).toJson());
    QEventLoop loop;QTimer poll,deadline;
    poll.setInterval(10);deadline.setSingleShot(true);
    QObject::connect(&poll,&QTimer::timeout,&loop,[&]{if(log().count("duration-must-be-5-to-900-seconds")>=2)loop.quit();});
    QObject::connect(&deadline,&QTimer::timeout,&loop,&QEventLoop::quit);
    poll.start();deadline.start(3000);loop.exec();poll.stop();deadline.stop();
    const auto count=log().count("duration-must-be-5-to-900-seconds");
    if(count!=2)std::fprintf(stderr,"watcher rejection count=%d; log=%s\n",count,log().constData());
    check(count==2,"atomic request replacement is observed by directory watcher");
    write(QJsonDocument(invalid).toJson());QTimer::singleShot(100,&loop,&QEventLoop::quit);loop.exec();
    check(log().count("duration-must-be-5-to-900-seconds")==count,"duplicate file notification is idempotent");
    Unbound::SpeedEditorTraceFile trace;
    check(trace.open(files.path(),"fixture"),"capture artifact opens once without overwrite");
    for(int i=0;i<10000;++i)check(trace.append("sample",{{"index",i}}),"trace sample persisted");
    check(trace.flush() && trace.healthy(),"complete trace flushes independently of rotating logs");
    QFile captured(trace.path());check(captured.open(QIODevice::ReadOnly),"trace artifact readable");
    const auto content=captured.readAll();
    check(content.count('\n')==10000 && content.contains("\"index\":0}") && content.contains("\"index\":9999"),
        "first and last observations retained in one capture artifact");
    Unbound::SpeedEditorTraceFile duplicate;
    check(!duplicate.open(files.path(),"fixture"),"existing capture cannot be truncated");
    std::array<unsigned char,13> physical{{4,1}};
    Unbound::MacSpeedEditorReports::arm();
    Unbound::MacSpeedEditorReports::record(nullptr,0,kIOHIDReportTypeInput,4,physical.data(),physical.size());
    physical[1]=0;
    Unbound::MacSpeedEditorReports::record(nullptr,0,kIOHIDReportTypeInput,4,physical.data(),physical.size());
    Unbound::MacSpeedEditorReports::disarm();
    Unbound::SpeedEditorReportStream stream;
    const auto reports=stream.drain([](std::uintptr_t){return 7;});
    check(reports.size()==2 && stream.count()==2 && !stream.errorCount(),"native raw reports reach GUI stream");
    if(reports.size()==2) {
        const auto down=reports[0]["decoded"].toArray().first().toObject();
        const auto up=reports[1]["decoded"].toArray().first().toObject();
        check(down["down"].toArray()==QJsonArray{1} && up["up"].toArray()==QJsonArray{1},
            "GUI stream retains complete button edges");
        check(reports[0]["device"].toInt()==7 && reports[0]["raw"].toString().startsWith("0401"),
            "raw bytes and shared device ordinal preserved");
    }
    std::printf("input probe guards: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
