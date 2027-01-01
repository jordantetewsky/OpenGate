// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/speededitorphysicalinput.h"
#include <QTemporaryDir>

namespace Unbound {
// Use the native queue fixture, production port conversion and a reopened
// profile. The final command and motion sinks represent Resolve's GUI.
template<class Hardware>
class SpeedEditorGestureMatrix {
    using Runtime=SpeedEditorCommandRuntime;
    using Routing=SpeedEditorNativeRouting;
    QTemporaryDir directory;
    Routing route;
    QStringList commands;
    int native=0,failed=0;
    double clock=0;
    std::unique_ptr<Runtime> runtime;
    void verify(const char *key,const char *gesture,const QStringList &expected) {
        if(native || commands!=expected || *route.failure()) {
            ++failed;
            std::fprintf(stderr,"FAIL %s / %s: native=%d actual=%s expected=%s\n",key,gesture,native,
                         qPrintable(commands.join(",")),qPrintable(expected.join(",")));
        }
        commands.clear();
        native=0;
    }
    void deliver(double elapsed=.01) {
        clock+=elapsed;
        int selector=0,value=0;
        Hardware::drain(selector,value);
        if(selector)++native;
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,.0001,false);
        runtime->drain();
    }
    void press(int key) {
        Hardware::edge(key,true);
        Hardware::pressedKey(key);
        Hardware::reportedKeys(key);
        deliver();
    }
    void release(const SpeedEditorPhysicalKey &button) {
        if(!button.silentRelease)Hardware::edge(button.logicalKey,false);
        Hardware::pressedKey(0);
        deliver();
    }
    void turn(int direction,int mode=1,bool operation=false) {
        MacSpeedEditorEvents::Frame frame{};
        frame.arguments[0]=Hardware::address();
        frame.arguments[1]=operation?307:mode==2?598:557;
        frame.arguments[2]=direction;
        frame.arguments[3]=!operation && mode!=2;
        frame.preserved[2]=reinterpret_cast<std::uintptr_t>(Hardware::device.data());
        frame.link=Hardware::state().slide+(operation?0x1009b0c08ULL:mode==2?0x1009b0c74ULL:0x1009b0bd4ULL);
        Hardware::put(Hardware::device.data()+0x90,mode);
        Routing::enqueue(frame);
        deliver();
    }
    void setup(const QJsonObject &controls,const QJsonObject &chords={}) {
        runtime.reset();
        Hardware::reset();
        Hardware::put(Hardware::device.data()+0x90,1);
        const auto path=directory.filePath("matrix.json");
        SpeedEditorProfiles saved(path);
        if((!saved.writable() && !saved.create("Matrix").isEmpty()) ||
           !saved.edit(controls).isEmpty()) {
            qFatal("Failed to save the Speed Editor matrix profile");
        }
        for(auto it=chords.begin();it!=chords.end();++it)
            if(!saved.assignChord(it.key(),it.value().toString()).isEmpty())qFatal("Failed to assign chord");
        if(!saved.save().isEmpty())qFatal("Failed to commit matrix profile");
        Runtime::Port port;
        SpeedEditorPhysicalInput::connect(port,route);
        port.acquire=[] {return QString{};};
        port.clock=[this]{return clock;};
        port.blocked=[] {return QString{};};
        port.contexts=[] {return QStringList{"EditTimeline"};};
        port.capture=[](const QSet<QString> &ids) {
            NativeCommandDescriptors::Snapshot out;
            out.status=NativeCommandDescriptors::Status::Ready;
            for(const auto &id:ids)out.commands.insert(id,{id,id,{}});
            return out;
        };
        port.inspect=[](const auto &) {
            NativeCommandDispatch::Result result;
            result.status=NativeCommandDispatch::Status::Supported;
            return result;
        };
        port.execute=[this](const auto &command) {
            commands.append(command.id);
            NativeCommandDispatch::Result result;
            result.status=NativeCommandDispatch::Status::Invoked;
            return result;
        };
        port.motion=[this](const QString &id,int steps,bool finish) {
            if(!id.isEmpty())commands.append(finish?"finish":id+QString::number(steps));
            return QString{};
        };
        port.nativeTap=[this](const QString &key){commands.append("native:"+key);return QString{};};
        const auto ready=port.takeReady;
        port.takeReady=[this,ready] {
            auto events=ready();
            for(auto &event:events)event.time=clock;
            return events;
        };
        clock=1;
        runtime=std::make_unique<Runtime>(std::make_shared<SpeedEditorProfiles>(path),std::move(port));
        runtime->refresh();
        commands.clear();
    }
    static QJsonObject assign(QJsonObject controls,const QString &key,const QString &gesture,const QString &command,
                              const QString &modifier={}) {
        return SpeedEditorProfileEdits::assign(controls,key,gesture,{{"command",command}},modifier);
    }
public:
    int run() {
        QJsonObject controls;
        for(const auto &button:speedEditorPhysicalKeys) {
            const QString key=button.key;
            controls=assign(controls,key,"press",key+"Tap");
            controls=assign(controls,key,"double_press",key+"Double");
            controls=assign(controls,key,"hold",key+"Hold");
            controls=assign(controls,key,"hold_left","timeline-zoom-out");
            controls=assign(controls,key,"hold_right","timeline-zoom-in");
        }
        setup(controls);
        for(const auto &button:speedEditorPhysicalKeys) {
            const QString key=button.key;
            press(button.logicalKey);
            release(button);
            deliver(.15);
            verify(button.key,"single",{key+"Tap"});
            press(button.logicalKey);
            release(button);
            press(button.logicalKey);
            release(button);
            verify(button.key,"double",{key+"Double"});
            press(button.logicalKey);
            deliver(.3);
            deliver();
            release(button);
            verify(button.key,"hold",{key+"Hold"});
            press(button.logicalKey);
            turn(-2,1,button.operation);
            turn(3,1,button.operation);
            release(button);
            verify(button.key,"dial",{"timeline-zoom-out-2","timeline-zoom-in3","finish"});
        }
        for(const auto &button:speedEditorPhysicalKeys) {
            const QString key=button.key;
            auto layers=SpeedEditorProfileEdits::behavior({},key,"modifier");
            for(const auto &partner:speedEditorPhysicalKeys) {
                if(partner.logicalKey==button.logicalKey)continue;
                layers=assign(layers,partner.key,"press","base");
                layers=assign(layers,partner.key,"press",QString(partner.key)+"Alternate",key);
                layers=assign(layers,partner.key,"double_press",QString(partner.key)+"AlternateDouble",key);
                layers=assign(layers,partner.key,"hold_left","vertical-drag-down",key);
                layers=assign(layers,partner.key,"hold_right","vertical-drag-up",key);
            }
            setup(layers);
            for(const auto &partner:speedEditorPhysicalKeys) {
                if(partner.logicalKey==button.logicalKey)continue;
                const auto pair=QByteArray(button.key)+" + "+partner.key;
                press(button.logicalKey);
                Hardware::reportedKeys(button.logicalKey,partner.logicalKey);
                deliver();
                Hardware::reportedKeys(button.logicalKey);
                deliver();
                release(button);
                deliver(.15);
                verify(pair.constData(),"modifier tap",{QString(partner.key)+"Alternate"});
                press(button.logicalKey);
                for(int tap=0;tap<2;++tap) {
                    Hardware::reportedKeys(button.logicalKey,partner.logicalKey);
                    deliver();
                    Hardware::reportedKeys(button.logicalKey);
                    deliver();
                }
                release(button);
                deliver(.15);
                verify(pair.constData(),"modifier double",{QString(partner.key)+"AlternateDouble"});
                press(button.logicalKey);
                Hardware::reportedKeys(button.logicalKey,partner.logicalKey);
                turn(-1,1,button.operation);
                turn(1,1,button.operation);
                Hardware::reportedKeys(button.logicalKey);
                deliver();
                release(button);
                verify(pair.constData(),"modifier dial",{"vertical-drag-down-1","vertical-drag-up1","finish"});
            }
        }
        for(const auto &mode:QStringList{"shtl","jog","scrl","dial"}) {
            controls=assign(controls,mode,"left","timeline-zoom-out");
            controls=assign(controls,mode,"right","timeline-zoom-in");
        }
        setup(controls);
        for(int mode:{1,2,3}) {
            turn(-2,mode);
            turn(2,mode);
            verify(mode==1?"jog":mode==2?"shtl":"scrl","mode",{"timeline-zoom-out-2","timeline-zoom-in2"});
        }
        setup(controls.value("dial").isObject()?QJsonObject{{"dial",controls["dial"]}}:QJsonObject{});
        turn(-2);
        turn(2);
        verify("dial","default",{"timeline-zoom-out-2","timeline-zoom-in2"});
        QJsonObject pairs;
        for(const auto &first:speedEditorPhysicalKeys)for(const auto &second:speedEditorPhysicalKeys) {
            if(first.logicalKey==second.logicalKey)continue;
            const auto pair=SpeedEditorChords::id({first.key,second.key});
            pairs[pair]=pair+"Chord";
        }
        setup({},pairs);
        for(const auto &first:speedEditorPhysicalKeys)for(const auto &second:speedEditorPhysicalKeys) {
            if(first.logicalKey==second.logicalKey)continue;
            const auto pair=SpeedEditorChords::id({first.key,second.key});
            press(first.logicalKey);
            Hardware::reportedKeys(first.logicalKey,second.logicalKey);
            deliver();
            Hardware::reportedKeys(first.logicalKey);
            deliver();
            release(first);
            deliver(.15);
            verify(qPrintable(pair),"chord",{pair+"Chord"});
        }
        for(const auto &key:speedEditorPhysicalKeys) {
            press(key.logicalKey);
            release(key);
            deliver(.15);
            verify(key.key,"single on a chord member",{QString("native:")+key.key});
        }
        std::printf("Speed Editor profile matrix: 40 buttons, 1560 ordered pairs, 3 modes, default dial, %d failures\n",failed);
        return failed;
    }
};
}
