// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletap.h"
#include "speededitordialcommands.h"
#include "speededitorruntimebindings.h"
#include "markercolorcommands.h"
#include <QHash>

namespace Unbound {
// One device's button edges and jog movements. The saved resolver determines
// which layer applies. A release never fires a single after a hold or a turn.
class SpeedEditorGestureSession {
public:
    using Bindings=SpeedEditorRuntimeBindings;
    using Binding=Bindings::Binding;
    struct Action {
        enum Wheel {None,Open,Confirm};
        QString command;
        int steps=0;
        bool finish=false;
        QString nativeTap{};
        Wheel wheel=None;
        QString owner{};
    };
    bool idle() const {return held.isEmpty() && pending.isEmpty() && mode=="dial";}
    QList<Action> press(const Bindings &bindings,const QString &key,const QStringList &contexts,double now) {
        QList<Action> actions;
        if(held.contains(key))return actions;
        const auto role=bindings.role(key);
        if(role==Bindings::Role::Modifier) {
            held.insert(key,{});
            return actions;
        }
        if(role==Bindings::Role::Mode) {
            held.insert(key,{});
            mode=key;
            return actions;
        }
        const auto modifiers=heldModifiers(bindings);
        auto &button=held[key];
        button.started=now;
        button.single=bindings.resolve(key,"press",contexts,modifiers);
        button.hold=bindings.resolve(key,"hold",contexts,modifiers);
        button.left=bindings.resolve(key,"hold_left",contexts,modifiers);
        button.right=bindings.resolve(key,"hold_right",contexts,modifiers);
        const auto twice=bindings.resolve(key,"double_press",contexts,modifiers);
        if(pending.contains(key) && pending[key].modifier!=button.single.modifier) {
            emitSingle(actions,key);
            taps.remove(key);
        }
        if(twice.kind==Bindings::Kind::Command) {
            auto &tap=taps[key];
            const auto decision=tap.press(1,now,true,false).decision;
            if(decision.action==KeyboardDoubleTap::Action::Double) {
                pending.remove(key);
                button.used=true;
                actions.append({twice.commandId});
            } else if(decision.action==KeyboardDoubleTap::Action::Single)emitSingle(actions,key);
            button.deferred=true;
        } else if(!canHold(button) && button.single.kind!=Bindings::Kind::Native) {
            if(button.single.kind==Bindings::Kind::Command)actions.append({button.single.commandId});
            button.used=true;
        }
        return actions;
    }
    QList<Action> release(const QString &key,double now) {
        QList<Action> actions;
        if(!held.contains(key))return actions;
        const auto button=held.take(key);
        if(mode==key)mode="dial";
        if(button.markerWheel)actions.append({button.hold.commandId,0,false,{},Action::Confirm,key});
        if(button.turned)actions.append({{},0,true});
        if(button.used) {
            taps.remove(key);
        } else if(button.deferred) {
            pending.insert(key,button.single);
            const auto result=taps[key].release(1,now);
            if(result.decision.action==KeyboardDoubleTap::Action::Single)emitSingle(actions,key);
        } else appendSingle(actions,button.single);
        return actions;
    }
    QList<Action> tick(double now) {
        QList<Action> actions;
        for(auto it=held.begin();it!=held.end();++it) {
            auto &button=it.value();
            if(button.used || now-button.started<holdTime || button.hold.kind!=Bindings::Kind::Command ||
               continuous(button.hold))continue;
            button.used=true;
            taps.remove(it.key());
            button.markerWheel=MarkerColorCommands::isSelector(button.hold.commandId);
            if(button.markerWheel)actions.append({button.hold.commandId,0,false,{},Action::Open,it.key()});
            else actions.append({button.hold.commandId});
        }
        for(const auto &key:pending.keys())
            if(taps[key].tick(now).action==KeyboardDoubleTap::Action::Single)emitSingle(actions,key);
        return actions;
    }
    QList<Action> jog(const Bindings &bindings,int delta,const QStringList &contexts) {
        if(!delta)return {};
        for(auto it=held.begin();it!=held.end();++it) {
            auto &button=it.value();
            const auto &specific=delta<0?button.left:button.right;
            const auto &direction=specific.kind==Bindings::Kind::Native && continuous(button.hold)
                                  ?button.hold:specific;
            if(direction.kind!=Bindings::Kind::Command)continue;
            button.used=button.turned=true;
            taps.remove(it.key());
            return {{direction.commandId,delta}};
        }
        const auto modifiers=heldModifiers(bindings);
        const auto direction=bindings.resolve(mode,delta<0?"left":"right",contexts,modifiers);
        if(direction.kind!=Bindings::Kind::Command)return {};
        if(!direction.modifier.isEmpty())held[direction.modifier].turned=true;
        else if(held.contains(mode))held[mode].turned=true;
        return {{direction.commandId,delta}};
    }
private:
    struct Button {
        Binding single,hold,left,right;
        double started=0;
        bool used=false,deferred=false,turned=false;
        bool markerWheel=false;
    };
    static constexpr double holdTime=.25;
    QHash<QString,Button> held;
    QHash<QString,KeyboardDoubleTap> taps;
    QHash<QString,Binding> pending;
    QString mode="dial";
    static bool continuous(const Binding &binding) {
        return binding.commandId=="speed-editor.native.move" || binding.commandId==SpeedEditorDialCommands::zoomBoth;
    }
    static bool canHold(const Button &button) {
        return button.hold.kind==Bindings::Kind::Command || button.left.kind==Bindings::Kind::Command ||
               button.right.kind==Bindings::Kind::Command;
    }
    QStringList heldModifiers(const Bindings &bindings) const {
        QStringList keys;
        for(const auto &key:held.keys())if(bindings.role(key)==Bindings::Role::Modifier)keys.append(key);
        return keys;
    }
    static void appendSingle(QList<Action> &actions,const Binding &binding) {
        if(binding.kind==Bindings::Kind::Command)actions.append({binding.commandId});
        else if(binding.kind==Bindings::Kind::Native)actions.append({{},0,false,binding.key});
    }
    void emitSingle(QList<Action> &actions,const QString &key) {
        appendSingle(actions,pending.take(key));
    }
};
}
