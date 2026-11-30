// SPDX-License-Identifier: MIT
#pragma once
#include "nativearrangementplan.h"
#include "pageworkspacestate.h"

namespace Unbound {
// Eligibility only: reuse an existing page owner when a preset changes its
// presentation, not its panel membership. No live widgets or duplicate state.
struct WorkspaceRetention {
    static bool compatible(const QJsonObject &current,const QJsonObject &next,
                           const QSet<QString> &independent={}) {
        if(PageWorkspaceState::mode(current)!=PageWorkspaceState::mode(next) ||
           !current["groups"].toArray().isEmpty() || !next["groups"].toArray().isEmpty())return false;
        const auto from=current["native_arrangement"].toObject(),to=next["native_arrangement"].toObject();
        const auto names=from["panels"].toObject().keys();
        if(names.isEmpty() || names!=to["panels"].toObject().keys() ||
           from["kind"]!=to["kind"] || from["anchor"]!=to["anchor"] || from["page"]!=to["page"])return false;
        QSet<QString> available(names.begin(),names.end());
        if(from.contains("anchor"))available.insert(from["anchor"].toString());
        NativeArrangementPlan a,b;
        if(!NativeArrangementPlan::parse(from,"edit",available,a).isEmpty() ||
           !NativeArrangementPlan::parse(to,"edit",available,b).isEmpty())return false;
        for(const auto &name:independent)if(available.contains(name))return false;
        // Other sessions must keep their placement. Independent tools are
        // already preserved by the shared workspace application policy.
        const auto oldPanels=current["panels"].toObject(),newPanels=next["panels"].toObject();
        QSet<QString> all;
        for(auto it=oldPanels.begin();it!=oldPanels.end();++it)all.insert(it.key());
        for(auto it=newPanels.begin();it!=newPanels.end();++it)all.insert(it.key());
        for(const auto &name:all) {
            if(independent.contains(name))continue;
            if(available.contains(name)) {
                if(!oldPanels.contains(name) || !newPanels.contains(name))return false;
            } else if(oldPanels[name]!=newPanels[name])return false;
        }
        return true;
    }
};
}
