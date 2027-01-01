// SPDX-License-Identifier: MIT
#pragma once
#include <functional>
#include "groupvisibility.h"
namespace Unbound {
// A single door can change the visibility of its ancestors. Other branches
// already have their logical state, including tabs covered by another page.
class PanelVisibilityPath {
public:
    PanelVisibilityPath(QWidget *leaf,QWidget *root) {
        for(auto node=leaf;node;node=node->parentWidget()) {
            if(auto split=qobject_cast<QSplitter *>(node))splitters.prepend(split);
            if(auto tabs=qobject_cast<QTabWidget *>(node))tabGroups.append(tabs);
            if(node==root)break;
        }
    }
    QList<QSplitter *> splitters;
    QList<QTabWidget *> tabGroups;
    void apply(QWidget *leaf,QWidget *root,GroupVisibility &state,bool visible) const {
        for(auto node=leaf;node;) {
            auto stack=qobject_cast<QStackedWidget *>(node->parentWidget());
            auto tabs=stack?qobject_cast<QTabWidget *>(stack->parentWidget()):nullptr;
            node->setVisible(visible && (!tabs || tabs->currentWidget()==node));
            if(node==root)break;
            if(tabs) {
                state.tabVisibility(tabs,node,visible,false);
                visible=false;
                for(int i=0;i<tabs->count();++i)visible|=tabs->isTabVisible(i);
                node=tabs;
            } else {
                auto split=qobject_cast<QSplitter *>(node->parentWidget());
                if(!split)break;
                visible=false;
                for(int i=0;i<split->count();++i)visible|=!split->widget(i)->isHidden();
                node=split;
            }
        }
    }
};
// Collapse empty split/tab branches, retaining the structure for later reveal.
// Logical visibility is distinct from being the currently selected tab page.
inline bool applyPanelLayoutVisibility(QWidget *node,GroupVisibility &state,const std::function<bool(const QString &)> &visible) {
    if (!node) return false;
    bool any=false;
    if (auto tabs=qobject_cast<QTabWidget *>(node)) {
        for (int i=0;i<tabs->count();++i) {
            auto page=tabs->widget(i); const bool shown=applyPanelLayoutVisibility(page,state,visible);
            state.tabVisibility(tabs,page,shown,false); any |= shown;
        }
    } else if (auto splitter=qobject_cast<QSplitter *>(node)) {
        for (int i=0;i<splitter->count();++i) any |= applyPanelLayoutVisibility(splitter->widget(i),state,visible);
    } else any=visible(node->property("groupPanel").toString());
    // QTabWidget controls its direct stacked page. Descendants of a covered
    // page must retain logical visibility so selecting that page reveals them.
    auto stack=qobject_cast<QStackedWidget *>(node->parentWidget());
    if (stack && qobject_cast<QTabWidget *>(stack->parentWidget()))
        node->setVisible(any && stack->currentWidget()==node);
    else node->setVisible(any);
    return any;
}
}
