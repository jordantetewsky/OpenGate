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
        enum Wheel {None,Open,Turn,Confirm};
        QString command;
        int steps=0;
        bool finish=false;
        QString nativeTap{};
        Wheel wheel=None;
        QString owner{};
    };
    bool idle() const {return held.isEmpty() && pending.isEmpty() && (mode=="dial" || speedEditorNativeMode(mode));}
    void setMode(const QString &key) {mode=key;}
    QString dialMode() const {return mode;}
    QStringList buttons() const {return held.keys();}
    QString heldOperation(const Bindings &bindings,const QStringList &contexts) const {
        const auto modifiers=heldModifiers(bindings);
        for(auto it=held.cbegin();it!=held.cend();++it) {
            if(bindings.role(it.key())!=Bindings::Role::Actions)continue;
            for(const auto &gesture:QStringList{"hold","hold_left","hold_right"}) {
                const auto command=bindings.resolve(it.key(),gesture,contexts,modifiers).commandId;
                if(SpeedEditorDialCommands::drag(command) || SpeedEditorDialCommands::edit(command))return command;
            }
        }
        return {};
    }
    static bool colorWheel(const QString &command) {
        return MarkerColorCommands::isSelector(command) || SpeedEditorDialCommands::clipColor(command);
    }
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
            mode=mode==key && !speedEditorNativeMode(key)?QString("dial"):key;
            return actions;
        }
        const auto modifiers=heldModifiers(bindings);
        auto &button=held[key];
        button.started=now;
        button.single=bindings.resolve(key,"press",contexts,modifiers);
        button.hold=bindings.resolve(key,"hold",contexts,modifiers);
        button.left=bindings.resolve(key,"hold_left",contexts,modifiers);
        button.right=bindings.resolve(key,"hold_right",contexts,modifiers);
        button.twice=bindings.resolve(key,"double_press",contexts,modifiers);
        const auto &twice=button.twice;
        const auto first=pending.constFind(key);
        if(first!=pending.cend() && (first->single.modifier!=button.single.modifier ||
           first->twice.modifier!=twice.modifier || first->twice.commandId!=twice.commandId ||
           first->twice.assignmentContext!=twice.assignmentContext)) {
            emitSingle(actions,key);
            taps.remove(key);
        }
        if(twice.kind==Bindings::Kind::Command) {
            auto &tap=taps[key];
            const auto decision=tap.press(1,now,true,false).decision;
            if(decision.action==KeyboardDoubleTap::Action::Double) {
                pending.remove(key);
                button.used=true;
                actions.append({twice.commandId,0,false,{},Action::None,key});
            } else if(decision.action==KeyboardDoubleTap::Action::Single)emitSingle(actions,key);
            button.deferred=true;
        } else if(!canHold(button) && button.single.kind!=Bindings::Kind::Native) {
            if(button.single.kind==Bindings::Kind::Command)actions.append({button.single.commandId,0,false,{},Action::None,key});
            button.used=true;
        }
        return actions;
    }
    QList<Action> release(const QString &key,double now) {
        QList<Action> actions;
        if(!held.contains(key))return actions;
        const auto button=held.take(key);
        if(button.wheelOpen)actions.append({button.hold.commandId,0,false,{},Action::Confirm,key});
        if(button.turned)actions.append({button.lastMotion,0,true,{},Action::None,key});
        if(button.used) {
            taps.remove(key);
        } else if(button.deferred) {
            pending.insert(key,{button.single,button.twice});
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
            button.wheelOpen=colorWheel(button.hold.commandId);
            if(button.wheelOpen)actions.append({button.hold.commandId,0,false,{},Action::Open,it.key()});
            else actions.append({button.hold.commandId,0,false,{},Action::None,it.key()});
        }
        for(const auto &key:pending.keys())
            if(taps[key].tick(now).action==KeyboardDoubleTap::Action::Single)emitSingle(actions,key);
        return actions;
    }
    QList<Action> jog(const Bindings &bindings,int delta,const QStringList &contexts) {
        if(!delta)return {};
        const auto modifiers=heldModifiers(bindings);
        for(auto it=held.begin();it!=held.end();++it) {
            auto &button=it.value();
            if(!colorWheel(button.hold.commandId) || (button.used && !button.wheelOpen))continue;
            QList<Action> actions;
            if(!button.wheelOpen) {
                button.used=button.wheelOpen=true;
                taps.remove(it.key());
                actions.append({button.hold.commandId,0,false,{},Action::Open,it.key()});
            }
            actions.append({button.hold.commandId,delta,false,{},Action::Turn,it.key()});
            return actions;
        }
        for(auto it=held.begin();it!=held.end();++it) {
            auto &button=it.value();
            if(bindings.role(it.key())!=Bindings::Role::Actions || (button.used && !button.turned))continue;
            const auto specific=bindings.resolve(it.key(),delta<0?"hold_left":"hold_right",contexts,modifiers);
            const auto hold=bindings.resolve(it.key(),"hold",contexts,modifiers);
            const auto &direction=continuous(hold) && (specific.kind==Bindings::Kind::Native ||
                specific.kind==Bindings::Kind::Unassigned || (!hold.modifier.isEmpty() && specific.modifier.isEmpty()))
                                  ?hold:specific;
            if(direction.kind!=Bindings::Kind::Command)continue;
            if(button.turned && !compatible(button.lastMotion,direction.commandId))return {};
            button.used=button.turned=true;
            button.lastMotion=direction.commandId;
            taps.remove(it.key());
            return {{direction.commandId,delta,false,{},Action::None,it.key()}};
        }
        auto direction=bindings.resolve(mode,delta<0?"left":"right",contexts,modifiers);
        if(mode!="dial" && direction.kind==Bindings::Kind::Native)
            direction=bindings.resolve("dial",delta<0?"left":"right",contexts,modifiers);
        if(direction.kind!=Bindings::Kind::Command)return {};
        const auto owner=direction.modifier.isEmpty()?mode:direction.modifier;
        // A latched mode has no release edge to close an edit transaction.
        if(SpeedEditorDialCommands::drag(direction.commandId) && direction.modifier.isEmpty())return {};
        if(held.contains(owner) && !direction.modifier.isEmpty()) {
            held[owner].turned=true;
            held[owner].lastMotion=direction.commandId;
        }
        return {{direction.commandId,delta,false,{},Action::None,owner}};
    }
private:
    struct Button {
        Binding single,twice,hold,left,right;
        double started=0;
        bool used=false,deferred=false,turned=false;
        bool wheelOpen=false;
        QString lastMotion;
    };
    static constexpr double holdTime=.25;
    QHash<QString,Button> held;
    QHash<QString,KeyboardDoubleTap> taps;
    struct PendingTap {Binding single,twice;};
    QHash<QString,PendingTap> pending;
    QString mode="dial";
    static bool continuous(const Binding &binding) {
        return SpeedEditorDialCommands::edit(binding.commandId) || binding.commandId==SpeedEditorDialCommands::zoomBoth;
    }
    static bool compatible(const QString &before,const QString &after) {
        return before==after || (SpeedEditorDialCommands::drag(before) && SpeedEditorDialCommands::drag(after)) ||
            (SpeedEditorDialCommands::zoom(before) && SpeedEditorDialCommands::zoom(after));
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
        if(binding.kind==Bindings::Kind::Command)actions.append({binding.commandId,0,false,{},Action::None,binding.key});
        else if(binding.kind==Bindings::Kind::Native)actions.append({{},0,false,binding.key});
    }
    void emitSingle(QList<Action> &actions,const QString &key) {
        appendSingle(actions,pending.take(key).single);
    }
};
}
