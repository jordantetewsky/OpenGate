// SPDX-License-Identifier: MIT
#pragma once
#include "nativeworkspacelayoutplan.h"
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
        const auto before=NativeWorkspaceLayoutPlan::layouts(from),after=NativeWorkspaceLayoutPlan::layouts(to);
        if (before.isEmpty() || before.size()!=after.size()) return false;
        QSet<QString> available;
        for (const auto &region:before) {
            const auto matches=std::find_if(after.begin(),after.end(),[&](const QJsonObject &entry) {
                return entry["anchor"]==region["anchor"] && entry["kind"]==region["kind"] &&
                    entry["panels"].toObject().keys()==region["panels"].toObject().keys();
            });
            if (matches==after.end()) return false;
            available.unite(NativeWorkspaceLayoutPlan::members(region));
        }
        if (!NativeWorkspaceLayoutPlan::validate(from,available).isEmpty() ||
            !NativeWorkspaceLayoutPlan::validate(to,available).isEmpty()) return false;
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
            } else if(oldPanels[name]!=newPanels[name]) {
                // A captured workspace includes inactive native panels. A
                // built-in recipe omits them and implies the default placement.
                const auto inactive=[](const QJsonValue &value) {
                    if(value.isUndefined()) return true;
                    const auto state=value.toObject();
                    return value.isObject() && !state["floating"].toBool() &&
                        !state.contains("native_hidden") && !state["expanded"].toBool();
                };
                if (!inactive(oldPanels[name]) || !inactive(newPanels[name])) return false;
            }
        }
        return true;
    }
};
}
