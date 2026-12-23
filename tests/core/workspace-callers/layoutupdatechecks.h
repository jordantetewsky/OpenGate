// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/panellayoutupdate.h"
#include "../../../src/core/panellayoutreconcile.h"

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
template<class Check> void layoutReconcileChecks(Check check) {
    using namespace Unbound;
    QWidget host;
    host.setAttribute(Qt::WA_DontShowOnScreen);
    auto layout=new QVBoxLayout(&host);
    QHash<QString,QWidget *> cells;
    for(const auto &id:{"timeline","source","program","mixer","inspector"}) {
        auto cell=new QWidget(&host);cell->setProperty("groupPanel",id);cells[id]=cell;
    }
    PanelLayoutCallbacks callbacks;
    callbacks.leaf=[&](const QString &id){return cells.value(id);};
    callbacks.title=[](const QString &id){return id;};
    const auto leaf=[](const QString &id){return QJsonObject{{"panel",id}};};
    const auto tabs=splitGroupTree(leaf("source"),leaf("program"),Qt::Orientation(0));
    const auto original=splitGroupTree(tabs,leaf("timeline"),Qt::Horizontal);
    auto root=PanelLayoutReconcile::apply(nullptr,original,&host,&host,callbacks);
    if(!root){check(false,"reconciler creates initial layout");return;}
    layout->addWidget(root);host.show();
    auto originalTabs=qobject_cast<QTabWidget *>(qobject_cast<QSplitter *>(root)->widget(0));
    const auto sourceParent=cells["source"]->parentWidget();
    const auto withMixer=insertGroupTree(original,leaf("mixer"),"timeline",Qt::Vertical,false);
    auto next=PanelLayoutReconcile::apply(root,withMixer,&host,&host,callbacks);
    check(next==root && originalTabs->parentWidget()==root && cells["source"]->parentWidget()==sourceParent,
          "docking into one split branch retains the root and untouched native tab surface");
    check(PanelLayoutUpdate::compatible(next,withMixer),"new split contains the intended real leaves");
    const auto withoutMixer=removeGroupLeaf(withMixer,"mixer");
    next=PanelLayoutReconcile::apply(root,withoutMixer,&host,&host,callbacks);
    check(next==root && cells["timeline"]->parentWidget()==root && cells["source"]->parentWidget()==sourceParent,
          "detaching collapses only the affected split branch");
    const auto withTab=insertGroupTree(original,leaf("inspector"),"source",Qt::Orientation(0),false);
    next=PanelLayoutReconcile::apply(root,withTab,&host,&host,callbacks);
    check(next==root && originalTabs->count()==3 && originalTabs->currentWidget()==cells["inspector"],
          "adding a tab retains the existing tab widget and selects the new panel");
    next=PanelLayoutReconcile::apply(root,removeGroupLeaf(withTab,"inspector"),&host,&host,callbacks);
    check(next==root && originalTabs->count()==2 && cells["source"]->parentWidget()==sourceParent,
          "removing a tab leaves other pages and their native parent intact");
    const auto wrapped=splitGroupTree(original,leaf("mixer"),Qt::Vertical);
    auto wrappedRoot=PanelLayoutReconcile::apply(root,wrapped,&host,&host,callbacks);
    auto wrapper=qobject_cast<QSplitter *>(wrappedRoot);
    check(wrapper && wrapper!=root && wrapper->widget(0)==root && cells["source"]->parentWidget()==sourceParent,
          "splitting the whole layout retains its previous tree and native descendants");
    if(wrappedRoot && layout->indexOf(wrappedRoot)<0)layout->addWidget(wrappedRoot);
    next=PanelLayoutReconcile::apply(wrappedRoot,original,&host,&host,callbacks);
    check(next==root && cells["source"]->parentWidget()==sourceParent,
          "removing the outer split promotes the original retained container");
    const auto bad=splitGroupTree(leaf("timeline"),leaf("timeline"),Qt::Horizontal);
    check(!PanelLayoutReconcile::apply(root,bad,&host,&host,callbacks) && PanelLayoutUpdate::compatible(root,original),
          "invalid topology has no effect on the existing surface");
}

}
