// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/pagecontext.h"
#include "../../core/panelancestry.h"
#include "../../core/timelineclipselection.h"
#include "../../core/nativetimelineclippaint.h"
#include "nativeedittiming.h"
#include <QCursor>
#include <QPointer>
#include <algorithm>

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
        return panelFor(contextWidget());
    }
    QGraphicsView *nativeMotionTarget() const {
        if (pageId != "edit" || !visiblePage) return nullptr;
        const auto views=activeViews();
        return views.size()==1 && NativeTimelineClipPaint::usesOriginalViewport(views.first())?
               views.first():nullptr;
    }
    QString selection(QVector<TimelineClipSelection::Clip> *captured=nullptr) const {
        if(captured)captured->clear();
        if(pageId!="edit")return "default";
        auto *widget=contextWidget();
        if(panelFor(widget)!="timeline")return "default";
        const auto views=activeViews();
        bool audio=false,video=false,selected=false;
        for(auto *view:views) {
            if(!view->isVisible())continue;
            for(const auto &clip:TimelineClipSelection::selected(view)) {
                if(!clip.object)continue;
                selected=true;if(captured)captured->append(clip);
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
        return audio!=video?(audio?QStringLiteral("audio"):QStringLiteral("video")):(selected?QStringLiteral("selected"):QStringLiteral("default"));
    }
    QList<QGraphicsView *> zoomViews() const {
        return activeViews();
    }
    QList<QGraphicsView *> activeViews() const {
        if(pageId!="edit" || !visiblePage)return {};
        auto candidates=visiblePage->findChildren<QGraphicsView *>("m_TiTimelineView");
        const auto pointed=timelineViews();
        for(auto *view:pointed)if(!candidates.contains(view))candidates.append(view);
        candidates.erase(std::remove_if(candidates.begin(),candidates.end(),[](QGraphicsView *view){
            return !view->isVisible() || !view->scene();
        }),candidates.end());
        if(candidates.size()<2)return candidates;
        QGraphicsView *active=nullptr;
        for(auto *view:candidates) {
            if(!NativeEditTiming::active(view))continue;
            if(active)return {};
            active=view;
        }
        return active?QList<QGraphicsView *>{active}:QList<QGraphicsView *>{};
    }
    QList<QGraphicsView *> timelineViews() const {
        if(pageId!="edit")return {};
        auto *widget=contextWidget();
        if(panelFor(widget)!="timeline")return {};
        QList<QGraphicsView *> views;
        for(auto *ancestor=widget;ancestor;ancestor=ancestor->parentWidget()) {
            if(ancestor->objectName()=="openGateTimelineContentViewport") {
                views=ancestor->findChildren<QGraphicsView *>("m_TiTimelineView",Qt::FindDirectChildrenOnly);break;
            }
            if(ancestor->objectName()=="m_TiTimelineView") {
                if(auto *view=qobject_cast<QGraphicsView *>(ancestor))views.append(view);break;
            }
            if(ancestor->objectName()=="frameConformTimelines" || ancestor->objectName()=="frameEditTimelinesContainer") {
                views=ancestor->findChildren<QGraphicsView *>("m_TiTimelineView");break;
            }
        }
        if(views.isEmpty() && visiblePage)views=visiblePage->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views;
    }
private:
    QPointer<QWidget> visiblePage;
    QString pageId;
    static QWidget *contextWidget() {
        auto *pointed=QApplication::widgetAt(QCursor::pos());
        if(panelFor(pointed)!="any")return pointed;
        return QApplication::focusWidget();
    }
public:
    static QString panelFor(QWidget *widget) {
        for(;widget;widget=panelParent(widget)) {
            const auto group=widget->property("groupPanel").toString();
            const auto name=group.isEmpty()?widget->objectName():group;
            if(name=="m_TiTimelineView" || name=="openGateTimelineContentLayer" ||
               name=="frameConformTimelines" || name=="frameEditTimelinesContainer" ||
               name=="frameTimelineTracksContainer")return "timeline";
            if(name=="frameViewerWidget" || name=="frameViewerDocker" ||
               name=="widgetEditSourcePlayer" || name=="widgetEditSourceTimelinePlayer" ||
               name=="widgetEditTimelinePlayer")return "viewer";
            if(name=="frameEditPageMediaPool" || name=="frameAudioPageMediaPool" ||
               name=="frameAudioPanelMediaPoolContainer")return "media-pool";
            if(name=="widgetEditInspector" || name=="frameEditInspectorTabsContainer" || name=="frameInspectorContainer")return "inspector";
            if(name=="frameEditAudioMeter" || name=="frameEditAudioMixer" || name=="frameTimelineMixerContainer")return "mixer";
        }
        return "any";
    }
};
}
