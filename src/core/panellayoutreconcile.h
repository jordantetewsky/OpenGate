// SPDX-License-Identifier: MIT
#pragma once
#include <QLayout>
#include "panellayoutsurface.h"
#include "panellayoutupdate.h"

namespace Unbound {
// Reconcile one structural edit at a time. A retained ancestor keeps its Qt
// container, native children and connections. Complex topology replacements
// still use the validated surface builder for the affected subtree.
class PanelLayoutReconcile {
public:
    static QWidget *apply(QWidget *root, const QJsonObject &tree, QWidget *host,
                          QObject *owner, const PanelLayoutCallbacks &callbacks) {
        QSet<QString> ids;
        QList<QPointer<QWidget>> leaves;
        if (!host || !owner || !validatePanelLayoutSurface(tree,callbacks,ids,leaves)) return nullptr;
        PanelLayoutReconcile edit(host,owner,callbacks,leaves);
        auto result=edit.reconcile(root,tree);
        if (result && result!=root && result->parentWidget()!=host) result->setParent(host);
        return result;
    }
private:
    PanelLayoutReconcile(QWidget *host,QObject *owner,const PanelLayoutCallbacks &callbacks,
                         const QList<QPointer<QWidget>> &leaves)
        : host(host),owner(owner),callbacks(callbacks),leaves(leaves) {}
    QWidget *reconcile(QWidget *old,const QJsonObject &tree) {
        if (PanelLayoutUpdate::apply(old,tree)) return old;
        if (old && editContainer(old,tree)) return old;
        auto next=buildPanelLayoutSurfaceNode(tree,host,owner,callbacks,leaves,0,
            [this,old](const QJsonObject &branch){return retainBranch(old,branch);});
        if (!next) return nullptr;
        if (next!=old) {
            if (next->parentWidget()!=host) next->setParent(host);
            if (old && !next->isAncestorOf(old)) retire(old);
        }
        return next;
    }
    QWidget *retainBranch(QWidget *node,const QJsonObject &tree) {
        if (!node || tree.contains("panel")) return nullptr;
        if (PanelLayoutUpdate::apply(node,tree)) return node;
        if (auto tabs=qobject_cast<QTabWidget *>(node)) {
            for (int i=0;i<tabs->count();++i)
                if (auto retained=retainBranch(tabs->widget(i),tree)) return retained;
        } else if (auto split=qobject_cast<QSplitter *>(node)) {
            for (int i=0;i<split->count();++i)
                if (auto retained=retainBranch(split->widget(i),tree)) return retained;
        }
        return nullptr;
    }
    void retire(QWidget *node) {
        if (host->layout() && host->layout()->indexOf(node)>=0) host->layout()->removeWidget(node);
        node->hide();
        if (node->parentWidget()!=host) node->setParent(host);
        // Panel leaves are owned by the session, including removed leaves.
        if (qobject_cast<QSplitter *>(node) || qobject_cast<QTabWidget *>(node)) node->deleteLater();
    }
    bool editContainer(QWidget *node,const QJsonObject &tree) {
        auto tabs=qobject_cast<QTabWidget *>(node);
        auto split=qobject_cast<QSplitter *>(node);
        const auto orientation=tree["orientation"].toString();
        if ((orientation=="tabs" && !tabs) ||
            ((orientation=="horizontal" || orientation=="vertical") && !split) ||
            tree.contains("panel")) return false;
        const auto children=tree["children"].toArray();
        QList<QWidget *> old;
        const int count=tabs?tabs->count():split->count();
        for(int i=0;i<count;++i) old.append(tabs?tabs->widget(i):split->widget(i));
        const int nextCount=children.size();
        if (qAbs(count-nextCount)>1) return false;
        // Only one edit is eligible: equal prefix and suffix of existing
        // topology, with at most one unmatched child on either side.
        int prefix=0;
        while(prefix<qMin(count,nextCount) && PanelLayoutUpdate::compatible(old[prefix],children[prefix].toObject())) ++prefix;
        int suffix=0;
        while(suffix<qMin(count,nextCount)-prefix &&
              PanelLayoutUpdate::compatible(old[count-1-suffix],children[nextCount-1-suffix].toObject())) ++suffix;
        const int removed=count-prefix-suffix, inserted=nextCount-prefix-suffix;
        if (removed>1 || inserted>1) return false;
        QWidget *replacement=nullptr;
        if (inserted) {
            replacement=reconcile(removed?old[prefix]:nullptr,children[prefix].toObject());
            if (!replacement) return false;
        } else if (removed) retire(old[prefix]);
        if (replacement && (!removed || replacement!=old[prefix])) {
            if (tabs) {
                const auto title=panelLayoutTitle(children[prefix].toObject(),callbacks.title);
                const int index=tabs->insertTab(prefix,replacement,title);
                tabs->setTabToolTip(index,title);
            } else split->insertWidget(prefix,replacement);
        }
        // Existing connections, selections, weights and dock section IDs share
        // the same presentation path as restoring an unchanged layout.
        const bool applied=PanelLayoutUpdate::apply(node,tree);
        if(applied && tabs) refreshPanelLayoutSections(tabs,callbacks);
        return applied;
    }
    QWidget *host;
    QObject *owner;
    const PanelLayoutCallbacks &callbacks;
    const QList<QPointer<QWidget>> &leaves;
};
}
