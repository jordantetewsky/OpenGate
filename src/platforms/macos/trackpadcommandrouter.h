// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/trackpadgesturesession.h"
#include "../../core/nativecommanddescriptors.h"
#include "../../core/nativecommanddispatch.h"
#include "../../core/timelineclipselection.h"
#include "../../core/pagecontext.h"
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
    void begin(int fingers) {
        QString scope="default";
        if(bindings.isEmpty()){session.begin(bindings,fingers,scope);return;}
        const auto flags=CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
        const QPair<CGEventFlags,QString> modifiers[]={{kCGEventFlagMaskShift,"shift"},{kCGEventFlagMaskAlternate,"option"},
            {kCGEventFlagMaskControl,"control"},{kCGEventFlagMaskCommand,"command"}};
        QString modifier;
        for(const auto &candidate:modifiers)if(flags&candidate.first) {
            if(!modifier.isEmpty()){modifier.clear();break;}modifier=candidate.second;
        }
        if(!modifier.isEmpty() && bindings[TrackpadGestureBindings::group(fingers)].toObject().contains(modifier))scope=modifier;
        else if(TrackpadGestureBindings::hasSelectionContext(bindings,fingers))scope=selectionScope();
        session.begin(bindings,fingers,scope);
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
    static QString selectionScope() {
        // Require the actual timeline focus. Other panels inherit default jog,
        // even when the timeline happens to retain an old clip selection.
        QGraphicsView *view=nullptr;
        for(auto *widget=QApplication::focusWidget();widget;widget=widget->parentWidget())
            if(widget->objectName()=="m_TiTimelineView") {view=qobject_cast<QGraphicsView *>(widget);break;}
        if(!view)return "default";
        bool audio=false,video=false;
        for(const auto &clip:TimelineClipSelection::selected(view)) {
            if(!clip.object)continue;
            QList<QGraphicsItem *> items{clip.object};
            for(int visited=0;!items.isEmpty() && visited<64;++visited) {
                auto *item=items.takeFirst();
                if(auto *object=item->toGraphicsObject()) {
                    audio|=object->inherits("UiTiAudioClip");video|=object->inherits("UiTiVideoClip");
                }
                for(auto *child:item->childItems())if(items.size()<64)items.append(child);
            }
        }
        return audio!=video?(audio?QStringLiteral("audio"):QStringLiteral("video")):QStringLiteral("default");
    }
};
}
