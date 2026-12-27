// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/trackpadgesturesession.h"
#include "../../core/nativecommanddescriptors.h"
#include "../../core/nativecommanddispatch.h"
#include "trackpadresolvecontext.h"
#include "trackpadnativeeditselection.h"
#include "nativeimageverification.h"
#include <CoreGraphics/CoreGraphics.h>

namespace Unbound {
// Captures native command descriptors at settings publication, resolves the
// gesture context once on admission, and dispatches only verified menu actions.
// Gesture geometry and the native jog queue remain independent.
class TrackpadCommandRouter {
public:
    using Route=TrackpadGestureSession::Route;
    void configure(QJsonObject value) {
        bindings=std::move(value);descriptors.clear();end();
        const auto ids=TrackpadGestureBindings::commandIds(bindings);
        if(!ids.isEmpty() && MacNativeImageVerification::supportedImage().valid)
            descriptors=NativeCommandDescriptors{}.capture(ids).commands;
    }
    QString page(){return context.page();}
    bool hasPage(int fingers,const QString &page) const{return TrackpadGestureBindings::hasPage(bindings,fingers,page);}
    void begin(int fingers,bool combined=false,int dragKey=0,std::optional<bool> heldOverride={}) {
        const auto page=context.page(),panel=context.panel();
        nativeTimeline = context.nativeMotionTarget();
        const auto flags=CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
        const QPair<CGEventFlags,QString> modifiers[]={{kCGEventFlagMaskShift,"shift"},{kCGEventFlagMaskControl,"control"},
            {kCGEventFlagMaskAlternate,"option"},{kCGEventFlagMaskCommand,"command"}};
        QStringList held;for(const auto &candidate:modifiers)if(flags&candidate.first)held.append(candidate.second);
        if(heldOverride) {
            const auto key=TrackpadGestureSession::modifierName(dragKey);
            if(*heldOverride && !held.contains(key))held.append(key);
            if(!*heldOverride)held.removeAll(key);
        }
        const auto modifier=held.join("+");
        const auto selected=bindings.isEmpty()?QString("default"):context.selection(&selectedClips);
        editSelection=page=="edit" && panel=="timeline"?TrackpadNativeEditSelection::capture():TrackpadNativeEditSelection::Observation{};
        const auto scope=TrackpadGestureBindings::combinedLayer(modifier,selected);
        gestureScope=TrackpadGestureBindings::contextKey(page,panel,scope);
        session.begin(bindings,fingers,gestureScope,selected,editSelection.kind,combined,dragKey);
    }
    void end(){session.end();editSelection={};gestureScope.clear();selectedClips.clear();nativeTimeline=nullptr;}
    void motionDelivered() const { NativeTimelineClipPaint::motionDelivered(nativeTimeline); }
    QString activeScope() const{return gestureScope;}
    QString source(const QString &gesture) const{return session.source(gesture);}
    const QVector<TimelineClipSelection::Clip> &clips() const{return selectedClips;}
    bool hasNativeEdit() const{return editSelection.kind!=Route::None;}
    int nativeEditPointCount()const{return editSelection.points.size();}
    bool nativeEditUnchanged() const{return !hasNativeEdit() || TrackpadNativeEditSelection::capture()==editSelection;}
    bool usedCustom() const {return session.usedCustom();}
    Route resolve(const QString &gesture,double now){return session.resolve(gesture,now);}
    std::optional<TrackpadGestureSession::Drag> drag(const Route &action,const QString &gesture,int key,bool inverted) const {
        const bool portable=(action.kind==Route::MoveClips || action.kind==Route::VerticalDrag) &&
                            !MacNativeImageVerification::supportedImage().valid;
        return session.drag(bindings,action,gesture,key,inverted,portable);
    }
    static NativeCommandIdentity::Command commandTarget(NativeCommandIdentity::Command command,const QString &scope) {
        // Resolve exposes the Cut and Edit split actions under the same label.
        // Resolve Layout and OpenGate both use the Edit Timeline menu action.
        const bool edit=!scope.isEmpty() && (!scope.contains(':') || scope.startsWith("edit:"));
        if(edit && command.context.id.isEmpty() && command.nativeId=="editM2SplitClip")
            command.nativeId="timelineSplitClip";
        return command;
    }
    QString execute(const QString &id) {
        if(qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget())return "Resolve is not ready for a trackpad command.";
        const bool verified=MacNativeImageVerification::supportedImage().valid;
        if(!verified && id.contains('.'))return "Trackpad command requires the native command catalog.";
        auto descriptor=verified ? descriptors.value(id) : NativeCommandIdentity::Command{id,id,{}};
        if(!NativeCommandDispatch::supports(descriptor))return "Trackpad command is unavailable in this Resolve session.";
        descriptor=commandTarget(descriptor,gestureScope);
        const auto result=(verified ? dispatch : menuDispatch).execute(descriptor);
        return result.status==NativeCommandDispatch::Status::Invoked?QString():result.reason;
    }
private:
    QJsonObject bindings;
    QHash<QString,NativeCommandIdentity::Command> descriptors;
    NativeCommandDispatch dispatch{[]{return MacNativeImageVerification::supportedImage().valid;}};
    NativeCommandDispatch menuDispatch=NativeCommandDispatch::menuActions();
    TrackpadGestureSession session;
    QString gestureScope;
    QVector<TimelineClipSelection::Clip> selectedClips;
    TrackpadNativeEditSelection::Observation editSelection;
    TrackpadResolveContext context;
    QPointer<QGraphicsView> nativeTimeline;
};
}
