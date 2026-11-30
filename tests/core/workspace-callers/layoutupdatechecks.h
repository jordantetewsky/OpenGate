// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/panellayoutupdate.h"

namespace OpenGateTest {
template<class Check> void layoutUpdateChecks(QWidget *root,Check check) {
    using namespace Unbound;
    const auto original=panelLayoutSnapshot(root);
    auto requested=original;
    requested["orientation"]="vertical";
    requested["sizes"]=QJsonArray{3,2};
    auto children=requested["children"].toArray();
    auto tabTree=children[0].toObject();tabTree["selected"]=1;
    children[0]=tabTree;requested["children"]=children;
    auto split=qobject_cast<QSplitter *>(root);
    auto tabs=root->findChild<QTabWidget *>();
    QPointer<QWidget> first=split->widget(0),second=split->widget(1);
    check(PanelLayoutUpdate::apply(root,requested),"compatible nested presentation updates in place");
    restorePanelLayoutProportions(root);
    check(first && second && split->widget(0)==first && split->widget(1)==second &&
        split->orientation()==Qt::Vertical && tabs->currentIndex()==1,
        "axis, proportions and selection changes retain existing containers");
    const auto sizes=split->sizes();
    check(qAbs(sizes[0]*2-sizes[1]*3)<=10,"retained splitter applies requested proportions");
    const auto before=panelLayoutSnapshot(root);
    auto invalid=requested;invalid["orientation"]="horizontal";
    auto invalidChildren=children;auto invalidTabs=tabTree;
    auto leaves=invalidTabs["children"].toArray();
    auto swapped=leaves;swapped[0]=leaves[1];swapped[1]=leaves[0];
    invalidTabs["children"]=swapped;invalidChildren[0]=invalidTabs;invalid["children"]=invalidChildren;
    check(!PanelLayoutUpdate::apply(root,invalid) && panelLayoutSnapshot(root)==before,
        "nested leaf reorder rejects atomically without changing parent orientation");
    invalidTabs=tabTree;invalidTabs["orientation"]="horizontal";
    invalidChildren[0]=invalidTabs;invalid["children"]=invalidChildren;
    check(!PanelLayoutUpdate::apply(root,invalid) && panelLayoutSnapshot(root)==before,
        "container-kind changes reject atomically for the existing reconstruction path");
    check(PanelLayoutUpdate::apply(root,original),"original presentation remains compatible after updates");
    restorePanelLayoutProportions(root);
}
}
