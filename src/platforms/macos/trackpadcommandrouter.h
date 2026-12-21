// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/trackpadgesturesession.h"
#include "../../core/nativecommanddescriptors.h"
#include "../../core/nativecommanddispatch.h"
#include "trackpadresolvecontext.h"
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
        if(!ids.isEmpty())descriptors=NativeCommandDescriptors{}.capture(ids).commands;
    }
    QString page(){return context.page();}
    bool hasPage(int fingers,const QString &page) const{return TrackpadGestureBindings::hasPage(bindings,fingers,page);}
    void begin(int fingers) {
        QString scope="default";
        const auto page=context.page(),panel=context.panel();
        const auto flags=CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
        const QPair<CGEventFlags,QString> modifiers[]={{kCGEventFlagMaskShift,"shift"},{kCGEventFlagMaskControl,"control"},
            {kCGEventFlagMaskAlternate,"option"},{kCGEventFlagMaskCommand,"command"}};
        QStringList held;for(const auto &candidate:modifiers)if(flags&candidate.first)held.append(candidate.second);
        const auto modifier=held.join("+");
        const auto modifierScope=TrackpadGestureBindings::contextKey(page,panel,modifier);
        const auto pageModifier=TrackpadGestureBindings::contextKey(page,"any",modifier);
        const auto group=bindings[TrackpadGestureBindings::group(fingers)].toObject();
        if(!modifier.isEmpty() && (group.contains(modifierScope) || group.contains(pageModifier)))scope=modifier;
        const auto selected=context.selection();
        if(scope=="default" && TrackpadGestureBindings::hasSelectionContext(bindings,fingers))scope=selected;
        session.begin(bindings,fingers,TrackpadGestureBindings::contextKey(page,panel,scope),selected);
    }
    void end(){session.end();}
    bool usedCustom() const {return session.usedCustom();}
    Route resolve(const QString &gesture,double now){return session.resolve(gesture,now);}
    QString execute(const QString &id) {
        const auto descriptor=descriptors.value(id);
        if(!NativeCommandDispatch::supports(descriptor))return "Trackpad command is unavailable in this Resolve session.";
        if(qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget())return "Resolve is not ready for a trackpad command.";
        const auto result=dispatch.execute(descriptor);
        return result.status==NativeCommandDispatch::Status::Invoked?QString():result.reason;
    }
private:
    QJsonObject bindings;
    QHash<QString,NativeCommandIdentity::Command> descriptors;
    NativeCommandDispatch dispatch{[]{return MacNativeImageVerification::supportedImage().valid;}};
    TrackpadGestureSession session;
    TrackpadResolveContext context;
};
}
