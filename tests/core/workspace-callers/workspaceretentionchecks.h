// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/workspaceretention.h"
namespace OpenGateTest {
template<class Check> void workspaceRetentionChecks(Check check) {
    using namespace Unbound;
    NativeArrangementPlan plan;plan.page="edit";plan.managed=true;
    plan.tree=splitGroupTree({{"panel","source"}},{{"panel","timeline"}},Qt::Horizontal);
    QJsonObject current{{"native_arrangement",plan.json()},{"panels",QJsonObject{
        {"source",QJsonObject{{"floating",true}}},{"timeline",QJsonObject{{"floating",true}}},
        {"inspector",QJsonObject{{"floating",false}}}}}};
    auto next=current;plan.hidden.insert("source");plan.tree["orientation"]="tabs";plan.tree["selected"]=1;
    next["native_arrangement"]=plan.json();
    check(WorkspaceRetention::compatible(current,next),"same native owner accepts different splits, tabs and visibility");
    auto builtin=next;
    auto builtinPanels=builtin["panels"].toObject();
    builtinPanels.remove("inspector");
    builtin["panels"]=builtinPanels;
    check(WorkspaceRetention::compatible(current,builtin),"omitted inactive panels keep the existing managed owner");
    auto hidden=current;
    auto hiddenPanels=hidden["panels"].toObject();
    hiddenPanels["inspector"]=QJsonObject{{"floating",false},{"native_hidden",true}};
    hidden["panels"]=hiddenPanels;
    check(!WorkspaceRetention::compatible(hidden,builtin),"explicit native visibility still requires restoration");
    auto invalid=next;invalid["groups"]=QJsonArray{QJsonObject{{"panels",QJsonArray{"source","timeline"}}}};
    check(!WorkspaceRetention::compatible(current,invalid),"floating-group changes require ownership recovery");
    invalid=next;auto native=invalid["native_arrangement"].toObject();native["anchor"]="source";invalid["native_arrangement"]=native;
    check(!WorkspaceRetention::compatible(current,invalid),"different native anchors cannot reuse the old owner");
    invalid=next;native=invalid["native_arrangement"].toObject();native["page"]="color";invalid["native_arrangement"]=native;
    check(!WorkspaceRetention::compatible(current,invalid),"retention cannot cross page boundaries");
    invalid=next;auto panels=invalid["panels"].toObject();panels["inspector"]=QJsonObject{{"floating",true}};invalid["panels"]=panels;
    check(!WorkspaceRetention::compatible(current,invalid),"outside-panel placement changes require normal restoration");
    check(WorkspaceRetention::compatible(current,invalid,{"inspector"}),"independent tool state is left to the existing preservation policy");
    check(!WorkspaceRetention::compatible(current,next,{"source"}),"independent tools inside a saved group cannot bypass ownership recovery");
    invalid=next;native=invalid["native_arrangement"].toObject();auto states=native["panels"].toObject();states.remove("source");native["panels"]=states;invalid["native_arrangement"]=native;
    check(!WorkspaceRetention::compatible(current,invalid),"changed or malformed native membership rejects retention");
}
}
