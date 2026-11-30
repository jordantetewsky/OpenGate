// SPDX-License-Identifier: MIT
#pragma once
#include "panellayoutsnapshot.h"
#include "grouplayout.h"

namespace Unbound {
// Update presentation on an existing tree only when every ordered leaf and
// container kind matches. Callers retain ownership, visibility and transaction
// guards; this helper never reparents content or creates replacement widgets.
class PanelLayoutUpdate {
public:
    static bool apply(QWidget *root,const QJsonObject &tree) {
        if(!compatible(root,tree))return false;
        update(root,tree);
        return true;
    }
private:
    static bool compatible(QWidget *node,const QJsonObject &tree) {
        if(!node)return false;
        if(tree.contains("panel"))
            return !qobject_cast<QSplitter *>(node) && !qobject_cast<QTabWidget *>(node) &&
                node->property("groupPanel").toString()==tree["panel"].toString();
        const auto children=tree["children"].toArray();
        const auto orientation=tree["orientation"].toString();
        auto tabs=qobject_cast<QTabWidget *>(node);
        auto split=qobject_cast<QSplitter *>(node);
        if(orientation=="tabs") {
            if(!tabs || tabs->count()!=children.size())return false;
        } else if(orientation=="horizontal" || orientation=="vertical") {
            if(!split || split->count()!=children.size())return false;
        } else return false;
        for(int i=0;i<children.size();++i)
            if(!compatible(tabs?tabs->widget(i):split->widget(i),children[i].toObject()))return false;
        return true;
    }
    static void update(QWidget *node,const QJsonObject &tree) {
        if(tree.contains("panel"))return;
        const auto children=tree["children"].toArray();
        auto tabs=qobject_cast<QTabWidget *>(node);
        auto split=qobject_cast<QSplitter *>(node);
        node->setProperty("openGateDockSection",groupSectionTarget(tree));
        if(split) {
            split->setOrientation(tree["orientation"]=="vertical"?Qt::Vertical:Qt::Horizontal);
            auto weights=tree["sizes"].toArray().toVariantList();
            if(weights.size()!=split->count()) {
                weights.clear();for(int i=0;i<split->count();++i)weights.append(1);
            }
            QList<int> sizes;
            for(const auto &weight:weights)sizes.append(qMax(1,weight.toInt()));
            split->setProperty("savedSizes",weights);
            split->setProperty("unboundVisibleSizes",QVariant::fromValue(sizes));
        }
        for(int i=0;i<children.size();++i)
            update(tabs?tabs->widget(i):split->widget(i),children[i].toObject());
        // Keep Qt's currentChanged delivery: its existing callback tracks the
        // selected widget even while the caller suppresses workspace refresh.
        if(tabs)tabs->setCurrentIndex(qBound(0,tree["selected"].toInt(),tabs->count()-1));
    }
};
}
