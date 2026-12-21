// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/pagecontext.h"
#include "../../core/timelineclipselection.h"
#include <QCursor>
#include <QPointer>

namespace Unbound {
// Resolves the visible page and the native panel under the current focus or
// cursor. Clip selection is inspected only when admitting a timeline gesture.
class TrackpadResolveContext {
public:
    QString page() {
        if(visiblePage && visiblePage->isVisible())return pageId;
        auto *main=resolveMainWindow();pageId=currentWorkspacePage(main);visiblePage=nullptr;
        const QHash<QString,QString> names{{"edit","WStackPage_Conform"},{"cut","WStackPage_FirstCut"},
            {"color","WStackPage_Color"},{"fairlight","WStackPage_Audio"},{"media","WStackPage_Browse"},
            {"fusion","WStackPage_Fusion"},{"deliver","WStackPage_Deliver"},{"photo","WStackPage_Photo"}};
        if(main && names.contains(pageId))visiblePage=main->findChild<QWidget *>(names.value(pageId));
        return pageId;
    }
    QString panel() const {
        const auto focused=panelFor(QApplication::focusWidget());
        const auto pointed=panelFor(QApplication::widgetAt(QCursor::pos()));
        return pointed!="any"?pointed:focused;
    }
    QString selection() const {
        if(pageId!="edit" || panel()!="timeline" || !visiblePage)return "default";
        bool audio=false,video=false;
        for(auto *view:visiblePage->findChildren<QGraphicsView *>("m_TiTimelineView")) {
            if(!view->isVisible())continue;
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
        }
        return audio!=video?(audio?QStringLiteral("audio"):QStringLiteral("video")):QStringLiteral("default");
    }
private:
    QPointer<QWidget> visiblePage;
    QString pageId;
    static QString panelFor(QWidget *widget) {
        for(;widget;widget=widget->parentWidget()) {
            const auto name=widget->objectName();
            if(name=="m_TiTimelineView" || name=="frameConformTimelines" || name=="frameTimelineTracksContainer")return "timeline";
            if(name=="frameViewerWidget" || name=="frameViewerDocker")return "viewer";
            if(name=="frameEditPageMediaPool" || name=="frameAudioPageMediaPool")return "media-pool";
            if(name=="frameEditInspectorTabsContainer" || name=="frameInspectorContainer")return "inspector";
            if(name=="frameEditAudioMixer" || name=="frameTimelineMixerContainer")return "mixer";
        }
        return "any";
    }
};
}
