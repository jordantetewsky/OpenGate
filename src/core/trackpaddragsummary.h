// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturesession.h"
#include <QLabel>

namespace Unbound {
// Show the two effective Timeline layers for the same selection. The editor
// and the live gesture use the same fallback order and combined direction.
class TrackpadDragSummary final : public QLabel {
public:
    explicit TrackpadDragSummary(QWidget *parent):QLabel(parent) {
        setObjectName("trackpadDragSummary");
        setTextFormat(Qt::PlainText);
        setWordWrap(true);
        hide();
    }
    void refresh(const QJsonObject &bindings,int fingers,QString selection,bool combined,int key,const QString &keyLabel) {
        if(!TrackpadGestureBindings::selectionLayer(selection))selection="selected";
        const auto modifier=TrackpadGestureSession::modifierName(key);
        TrackpadGestureSession base,held;
        base.begin(bindings,fingers,"edit:timeline:"+selection,selection,TrackpadGestureSession::Route::None,combined);
        held.begin(bindings,fingers,"edit:timeline:"+TrackpadGestureBindings::combinedLayer(modifier,selection),
                   selection,TrackpadGestureSession::Route::None,combined,key);
        const auto left=base.resolve("left",1.);
        const auto right=base.resolve("right",1.);
        const auto horizontal=[](const auto &route){
            return route.kind==TrackpadGestureSession::Route::MoveClips || route.kind==TrackpadGestureSession::Route::ClipDrag;
        };
        if(!horizontal(left) && !horizontal(right)){hide();return;}
        const auto action=[&](const auto &route,const QString &direction){
            return horizontal(route)?direction:route.label;
        };
        const auto vertical=[&](const QString &direction){
            const auto route=held.resolve(direction,1.);
            if(route.horizontalToVertical)return route.horizontalToVertical*(direction=="left"?-1:1)>0?tr("Up"):tr("Down");
            if(route.kind==TrackpadGestureSession::Route::ClipDrag || modifier.isEmpty())
                return tr("Vertical swipe");
            return route.label;
        };
        const auto context=selection=="audio"?tr("Audio selected"):selection=="video"?tr("Video selected"):tr("Selected clips");
        const auto plain=modifier.isEmpty()?tr("Key up"):tr("No %1").arg(keyLabel);
        setText(tr("Timeline · %1 · %2 fingers\n%3    ← %4     %5 →       Hold %6    ← %7     %8 →")
                .arg(context).arg(fingers).arg(plain,action(left,tr("Left")),action(right,tr("Right")),
                                              keyLabel,vertical("left"),vertical("right")));
        show();
    }
};
}
