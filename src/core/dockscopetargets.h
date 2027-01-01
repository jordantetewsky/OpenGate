// SPDX-License-Identifier: MIT
#pragma once
#include <QWidget>
#include <QVariant>
#include <QList>
#include <QSet>
#include <QSplitter>
#include <algorithm>
#include "droppolicy.h"
#include "docktitlebounds.h"
namespace Unbound {
inline QString dockSectionKey(QWidget *surface) {return surface?surface->property("openGateDockSection").toString():QString();}
inline QString dockTargetKey(QWidget *surface) {
    const auto section=dockSectionKey(surface);
    return !section.isEmpty()?section:surface?surface->property("groupPanel").toString():QString();
}
struct DockScopeHit { QWidget *surface=nullptr; QRect frame; DropSelection drop; };
// The outer eight pixels of a vertical stack select its complete side. Leaf
// edges remain reachable just inside; inset handles retain other section scopes.
inline DockScopeHit selectDockScope(const QList<QWidget *> &leaves,QWidget *window,QPoint pointer,bool nativeLeaves=false,
                                    DockGeometry *geometry=nullptr) {
    QList<QWidget *> sections;QSet<QWidget *> seen;DockScopeHit leaf;
    for(auto surface:leaves) {
        if(!surface || !surface->isVisible())continue;
        auto cell=nativeLeaves || surface->property("groupPanel").isValid()?surface:surface->parentWidget();
        if(!cell)continue;
        const QRect frame=geometry?geometry->frame(cell):dockVisibleBounds(cell);
        const QRect title=geometry?geometry->title(cell):dockTitleBounds(cell);
        if (title.contains(pointer)) {
            const auto titledFrame=frame.united(title);
            if(!leaf.surface || qint64(titledFrame.width())*titledFrame.height()<qint64(leaf.frame.width())*leaf.frame.height())
                leaf={surface,titledFrame,selectPanelDrop(titledFrame,pointer,DropPlacement::None,title)};
        }
        if(frame.contains(pointer) && (!leaf.surface || qint64(frame.width())*frame.height()<qint64(leaf.frame.width())*leaf.frame.height()))leaf={surface,frame,{}};
        for(auto parent=cell->parentWidget();parent && parent!=window;parent=parent->parentWidget())
            if(!dockSectionKey(parent).isEmpty() && parent->isVisible() && !seen.contains(parent)){seen.insert(parent);sections.append(parent);}
    }
    auto depth=[window](QWidget *node){int n=0;for(auto p=node->parentWidget();p&&p!=window;p=p->parentWidget())n+=!dockSectionKey(p).isEmpty();return n;};
    std::sort(sections.begin(),sections.end(),[&](QWidget *a,QWidget *b){return depth(a)<depth(b);});
    // Resolve full stack sides before child headers or midpoint handles. The
    // outermost vertical ancestor wins where several share the same boundary.
    for(auto section:sections) {
        auto split=qobject_cast<QSplitter *>(section);
        if(!split || split->orientation()!=Qt::Vertical)continue;
        const auto frame=geometry?geometry->frame(section):dockVisibleBounds(section);
        if(!frame.contains(pointer))continue;
        const int band=qMin(8,qMax(1,frame.width()/8));
        const bool left=pointer.x()<frame.left()+band;
        const bool right=pointer.x()>frame.right()-band;
        if(!left && !right)continue;
        auto drop=selectPanelDrop(frame,QPoint(left?frame.left():frame.right(),frame.center().y()));
        drop.region=QRect(left?frame.left():frame.right()-band+1,frame.top(),band,frame.height());
        return {section,frame,drop};
    }
    bool neutral=false;
    for(auto section:sections) {
        const QRect frame=geometry?geometry->frame(section):dockVisibleBounds(section);
        if(!frame.contains(pointer))continue;
        const auto title=geometry?geometry->title(section):dockTitleBounds(section);
        if (title.contains(pointer)) {
            if (const auto tabs = qobject_cast<QTabWidget *>(section); tabs && leaf.surface) {
                auto selected = tabs->currentWidget();
                if (selected == leaf.surface ||
                    (!nativeLeaves && !leaf.surface->property("groupPanel").isValid() &&
                     selected == leaf.surface->parentWidget()))
                    return leaf;
            }
            return {section,frame,selectPanelDrop(frame,pointer,DropPlacement::None,title)};
        }
        const int inset=depth(section)*30;
        const int x=qMin(inset,qMax(0,frame.width()/3-24)),y=qMin(inset,qMax(0,frame.height()/3-24));
        const int wide=qMax(8,qMin(72,frame.width()/3)),high=qMax(8,qMin(72,frame.height()/3));
        const QList<QRect> handles{
            QRect(frame.left()+x,frame.center().y()-high/2,qMin(24,frame.width()),high),
            QRect(frame.right()-x-qMin(24,frame.width())+1,frame.center().y()-high/2,qMin(24,frame.width()),high),
            QRect(frame.center().x()-wide/2,frame.top()+y,wide,qMin(24,frame.height())),
            QRect(frame.center().x()-wide/2,frame.bottom()-y-qMin(24,frame.height())+1,wide,qMin(24,frame.height()))};
        const QList<QPoint> edges{{frame.left(),frame.center().y()},{frame.right(),frame.center().y()},{frame.center().x(),frame.top()},{frame.center().x(),frame.bottom()}};
        for(int i=0;i<handles.size();++i) {
            if(handles[i].contains(pointer)){auto drop=selectPanelDrop(frame,edges[i]);drop.region=handles[i];return {section,frame,drop};}
            neutral|=handles[i].adjusted(-4,-4,4,4).contains(pointer);
        }
    }
    return neutral?DockScopeHit{}:leaf;
}
}
