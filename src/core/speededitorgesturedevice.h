// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorchordinput.h"
#include "speededitorgesturesession.h"

namespace Unbound {
// One device owns its pending chord and its ordinary gesture recognizer.
// Replayed edges use their original timestamp for hold and double-press.
class SpeedEditorGestureDevice : public SpeedEditorGestureSession {
public:
    bool idle() const {return chord.idle() && SpeedEditorGestureSession::idle();}
    QStringList buttons() const {return SpeedEditorGestureSession::buttons()+chord.buttons();}
    QList<Action> advance(const Bindings &bindings,const QJsonObject &chords,const QStringList &contexts,
                          double time,const QString &key={},int edge=-1,int steps=0) {
        QList<Action> result;
        const auto apply=[&](const SpeedEditorChordInput::Result &decision) {
            for(const auto &press:decision.replay)
                result+=SpeedEditorGestureSession::press(bindings,press.key,contexts,press.time);
            if(!decision.command.isEmpty())result.append({decision.command,0,false,{},Action::None,key});
            return decision.consumed;
        };
        if(!chord.idle())apply(chord.tick(chords,time));
        result+=tick(time);
        if(edge==1) {
            if(chords.isEmpty() || !apply(chord.press(chords,key,time)))result+=press(bindings,key,contexts,time);
        } else if(edge==0) {
            if(chord.idle() || !apply(chord.release(chords,key)))result+=release(key,time);
        } else if(edge==2) {
            if(!chord.idle())apply(chord.resolve(chords));
            result+=jog(bindings,steps,contexts);
        }
        return result;
    }
private:
    SpeedEditorChordInput chord;
};
}
