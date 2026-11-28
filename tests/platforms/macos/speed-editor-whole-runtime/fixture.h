// SPDX-License-Identifier: MIT
#pragma once
#include "../../../../src/core/speededitorcommandruntime.h"
#include "../../../../src/core/speededitorreportfilter.h"
#include <QTemporaryDir>
#include "../speed-editor-command-runtime/detector.h"
namespace {
using WholeRuntime=Unbound::SpeedEditorCommandRuntime;
using WholeDispatch=Unbound::NativeCommandDispatch;
using ReportFilter=Unbound::SpeedEditorReportFilter;
struct WholeFixture {
    using CommandDispatch=std::function<WholeDispatch::Result(const Unbound::NativeCommandIdentity::Command &)>;
    QTemporaryDir directory;
    std::shared_ptr<Unbound::SpeedEditorProfiles> profiles=std::make_shared<Unbound::SpeedEditorProfiles>(directory.path()+"/profiles.json");
    QMenu menu;
    QHash<QString,QAction *> actions;
    QHash<QString,int> calls;
    ReportFilter filter;
    QList<WholeRuntime::Mapping> mappings;
    QList<WholeRuntime::Request> ready;
    QList<QByteArray> forwarded;
    QList<quint16> nativePresses;
    QSet<quint16> nativeDown;
    QList<std::shared_ptr<Detector>> detectors;
    Unbound::SpeedEditorRuntimeCommands::Context context{{"EditTimeline"},"timeline-owner",{}};
    WholeDispatch dispatch;
    std::unique_ptr<WholeRuntime> runtime;
    double jogScale=5.;
    qint64 repeatNow=0;
    QString block;
    QSet<QString> captured;
    int captures=0;
    bool failCapture=false;
    bool published=true;
    explicit WholeFixture(bool contextAvailable=true,Unbound::SpeedEditorContinuousRuntime::Port continuous={},bool nativeEscWheel=false,
                          CommandDispatch execute={},CommandDispatch inspect={}):dispatch([]{return true;},[this] {
        QList<WholeDispatch::Candidate> result;
        for(auto action:actions)result.append({action,&menu});return result;
    },[this](QAction *,QMenu *owner){return owner==&menu;}) {
        for(const auto &id:QStringList{"zoomIn","zoomOut","nextMarker","previousMarker","singleAction","doubleAction","holdAction","editUndo","controlGoToMousePointer"}) {
            auto action=menu.addAction("Translated "+id);action->setObjectName(id);actions.insert(id,action);
            QObject::connect(action,&QAction::triggered,[this,id]{++calls[id];});
        }
        filter.connect(1);report(buttons({}));
        WholeRuntime::Port port;port.wholeReportRouting=true;port.nativeEscWheel=nativeEscWheel;
        const auto supportsContinuous=continuous.supports;
        continuous.current=[this](const auto &request){return filter.currentWheel(physicalInput(request));};
        port.continuous=std::move(continuous);
        port.repeatClock=[this]{return repeatNow;};
        for(const auto &key:Unbound::SpeedEditorPhysicalKeys::inventory)port.controls.append({QString::fromLatin1(key.key),key.rawKey,key.rawKey});
        port.gestures=[this](bool doubles,Unbound::SpeedEditorGestureSession::Emit emitGesture) {
            auto detector=std::make_shared<Detector>(doubles,std::move(emitGesture));detectors.append(detector);return detector;
        };
        port.acquire=[] {return QString();};
        port.publish=[this](const QList<WholeRuntime::Mapping> &next) {
            mappings=next;std::vector<ReportFilter::Mapping> converted;
            for(const auto &mapping:next) {
                auto role=ReportFilter::Role::Actions;
                if(mapping.role==Unbound::SpeedEditorRuntimeBindings::Role::Modifier)role=ReportFilter::Role::Modifier;
                else if(mapping.role==Unbound::SpeedEditorRuntimeBindings::Role::Mode)role=ReportFilter::Role::Mode;
                converted.push_back({std::uint16_t(mapping.logicalKey),mapping.token,role,mapping.heldWheel,mapping.nativeEscWheel});
            }
            published=filter.publish(converted);
        };
        port.takeReady=[this] {auto result=std::move(ready);ready.clear();return result;};
        port.release=[] {return true;};
        port.inputFailure=[this] {return QString::fromLatin1(filter.failure());};
        port.requestCurrent=[this](const WholeRuntime::Request &request) {
            return filter.current(physicalInput(request));
        };
        port.capture=[this,supportsContinuous](const QSet<QString> &ids) {
            ++captures;captured=ids;
            if(failCapture) {
                Unbound::NativeCommandDescriptors::Snapshot result;result.reason="fixture catalog unavailable";result.retryable=true;return result;
            }
            Unbound::NativeCommandDescriptors::Snapshot result;result.status=Unbound::NativeCommandDescriptors::Status::Ready;
            for(const auto &id:ids)if(actions.contains(id) || (supportsContinuous && supportsContinuous(id)))result.commands.insert(id,{id,id,{}});else result.missing.insert(id);
            return result;
        };
        port.inspect=[this,supportsContinuous,inspect](const auto &command){
            if(inspect)return inspect(command);
            if(supportsContinuous && supportsContinuous(command.id)) {WholeDispatch::Result result;result.status=WholeDispatch::Status::Supported;return result;}
            return dispatch.inspect(command);
        };
        port.execute=[this,execute](const auto &command){return execute?execute(command):dispatch.execute(command);};
        port.blocked=[this]{return block;};if(contextAvailable)port.contexts=[this]{return context;};
        runtime=std::make_unique<WholeRuntime>(profiles,std::move(port));runtime->refresh();
    }
    static QByteArray buttons(std::initializer_list<quint16> keys) {
        QByteArray result(13,0);result[0]=4;int offset=1;
        for(auto key:keys){result[offset++]=char(key&255);result[offset++]=char(key>>8);}return result;
    }
    static ReportFilter::Event physicalInput(const WholeRuntime::Request &request) {
        ReportFilter::Event event;event.deviceGeneration=request.device;event.epoch=request.epoch;
        event.token=request.token;event.rawKey=quint16(request.logicalKey);event.pressSequence=request.pressSequence;
        event.kind=request.wheel?ReportFilter::Kind::Wheel:ReportFilter::Kind::Button;event.wheelRevision=request.wheelRevision;
        for(const auto &modifier:request.modifiers)for(const auto &key:Unbound::SpeedEditorPhysicalKeys::inventory)
            if(modifier==QLatin1String(key.key))event.heldModifiers[event.modifierCount++]=key.rawKey;
        return event;
    }
    static QByteArray wheel(qint32 units) {
        QByteArray result(7,0);result[0]=3;result[1]=1;const auto bits=quint32(units);
        for(int i=0;i<4;++i)result[2+i]=char((bits>>(8*i))&255);return result;
    }
    QByteArray report(const QByteArray &input) {
        const auto batch=filter.process(1,reinterpret_cast<const unsigned char *>(input.constData()),std::size_t(input.size()));
        const auto output=batch.unchanged?input:QByteArray(reinterpret_cast<const char *>(batch.bytes.data()),int(batch.length));
        forwarded.append(output);
        for(int offset=0;offset<output.size();) {
            const auto tag=quint8(output[offset]);const int size=tag==4?13:tag==3?7:tag==10?5:1;
            if(offset+size>output.size())break;
            if(tag==4) {
                QSet<quint16> held;
                for(int i=0;i<6;++i) {
                    const auto key=quint16(quint8(output[offset+1+2*i])) | quint16(quint8(output[offset+2+2*i])<<8);
                    if(key)held.insert(key);
                }
                for(auto key:held)if(!nativeDown.contains(key))nativePresses.append(key);
                nativeDown=held;
            }
            offset+=size;
        }
        for(std::size_t i=0;i<batch.eventCount;++i) {
            const auto &event=batch.events[i];WholeRuntime::Request request;
            request.token=event.token;request.logicalKey=event.rawKey;request.device=event.deviceGeneration;
            request.epoch=event.epoch;request.pressed=event.pressed;request.pressSequence=event.pressSequence;
            request.wheelRevision=event.wheelRevision;
            request.wheel=event.kind==ReportFilter::Kind::Wheel;request.wheelUnits=event.wheelUnits;request.jogScale=jogScale;
            for(std::size_t j=0;j<event.modifierCount;++j)if(const auto key=Unbound::SpeedEditorPhysicalKeys::find(event.heldModifiers[j]))
                request.modifiers.append(QString::fromLatin1(key->key));
            ready.append(request);
        }
        return output;
    }
    QString clear(const QString &key,const QString &behavior="actions") {
        auto error=profiles->setBehavior(key,behavior);if(!error.isEmpty())return error;
        for(const auto &gesture:Unbound::SpeedEditorProfile::gestures(behavior)) {
            error=profiles->assign(key,gesture,{{"unassigned",true}});if(!error.isEmpty())return error;
        }
        return {};
    }
    void assign(const QString &key,const QString &gesture,const QString &command,const QString &modifier={},const QString &scope={}) {
        profiles->assign(key,gesture,{{"command",command}},modifier,scope);
    }
    void drain(){runtime->drain();}
};
}
