// SPDX-License-Identifier: MIT
#pragma once
#include "contextfixture.h"
#include <QStandardItemModel>
namespace OpenGateTest {
template<class Check> void checkNativeContexts(const Check &check) {
    using namespace Unbound;
    using namespace MacNativeCommandRecords;
    {
        // Exercise the installed Resolve Qt runtime's actual allocations, not
        // just fixture-authored byte layouts. No Resolve process is accessed.
        struct NativeValue {QString id,label;QList<int> scopes;};
        QMap<int,NativeValue> primary{{-1,{{},{},{}}},{7,{"EditTimeline","Edit Timeline",{0x40000}}},
            {33,{"FirstCutTimeline","Cut Timeline",{0x30000}}},{0x40000,{"EditPage","Edit Page",{}}}};
        QMap<int,QPair<QString,quint64>> secondary{{0x40000,{"EditPage",4}}};
        const auto registry=MacNativeCommandRecords::registry(MacNativeImageVerification::copyMemory,
            Address(&primary),Address(&secondary));
        check(registry.status.isEmpty() && registry.primary.size()==4 && registry.primary.value(7).id=="EditTimeline" &&
            registry.secondary.value(0x40000)=="EditPage","actual installed Qt QMap and QString ABI matches the bounded decoder");
        primary[7].label="Changed native label";
        check(!unchanged(MacNativeImageVerification::copyMemory,registry),"actual Qt container mutation invalidates captured registry");
    }
    {
        NativeContextMemory memory;const auto registry=memory.registry();
        check(registry.status.isEmpty() && registry.primary.value(33).id=="FirstCutTimeline" &&
              registry.primary.value(33).label=="Cut Timeline","native registry separates stable context IDs from display labels");
        const auto edit=memory.add("Context_toggleKeyframeCurve",7,-1,"EditTimeline");
        const auto cut=memory.add("Context_toggleKeyframeCurve",33,-1,"FirstCutTimeline");
        const auto keyframe=memory.add("Context_toggleKeyframeCurve",34,-1,"KeyframeEditorWidget");
        const auto global=memory.add("viewZoomSubZoomOut",-1,-1,"view",{},"Zoom Out");
        const auto panel=memory.add("viewZoomSubZoomOut",20,-1,"ColorTimelinePanel",{},"Zoom Out");
        const auto alias=memory.add("baseAction",7,-1,"EditTimeline","savedAlias");
        const auto composite=memory.add("nestedAction",7,0x40000,"EditTimeline");
        const auto page=memory.add("pageAction",0x40000,0x40000,"EditPage");
        const auto records=memory.snapshot(registry);
        check(records.status.isEmpty() && records.records[edit].id=="EditTimeline.Context_toggleKeyframeCurve" &&
            records.records[cut].id=="FirstCutTimeline.Context_toggleKeyframeCurve" &&
            records.records[keyframe].id=="KeyframeEditorWidget.Context_toggleKeyframeCurve",
            "identical base IDs retain distinct native panel identities");
        check(records.records[global].id=="viewZoomSubZoomOut" && records.records[panel].id=="ColorTimelinePanel.viewZoomSubZoomOut",
            "global menu category is not prepended but panel override is qualified");
        check(records.records[alias].id=="EditTimeline.savedAlias" && records.records[alias].baseId=="baseAction",
            "native persistence alias is selected without losing base action ID");
        check(records.records[composite].id=="EditPage.EditTimeline.nestedAction" &&
            records.records[page].id=="EditPage.pageAction","two native context fields follow ordered composition without repeating equal enums");
        QStandardItemModel model;
        for(auto address:{edit,cut,keyframe,global,panel,alias,composite,page}) {
            auto item=new QStandardItem(records.records[address].label);
            item->setData(QVariant::fromValue<qulonglong>(address),357);model.appendRow(item);
        }
        const auto projected=NativeCommandIdentity::Detail::project(&model,records,registry);
        check(projected.status.isEmpty() && projected.ids.size()==8 &&
            projected.contexts.value("FirstCutTimeline.Context_toggleKeyframeCurve").label=="Cut Timeline" &&
            projected.contexts.value("viewZoomSubZoomOut").id.isEmpty(),"projection exposes native context metadata with full identity keys");
        const auto aliasCommand=projected.commands.value("EditTimeline.savedAlias");
        check(aliasCommand.id=="EditTimeline.savedAlias" && aliasCommand.nativeId=="baseAction" &&
            aliasCommand.context.id=="EditTimeline" && aliasCommand.contextA==7 && aliasCommand.contextB==-1,
            "dispatch descriptor retains saved alias, base identity, and numeric native panel separately");
        check(projected.commands.value("EditPage.pageAction").contextA==0x40000 &&
            projected.commands.value("EditPage.pageAction").contextB==0x40000,
            "page descriptor preserves both native context coordinates");
        const auto globalCommand=projected.commands.value("viewZoomSubZoomOut");
        check(globalCommand.id=="viewZoomSubZoomOut" && globalCommand.nativeId=="viewZoomSubZoomOut" &&
            globalCommand.context.id.isEmpty(),"Application descriptor preserves exact native action identity without category prefix");
        check(projected.scopes.size()>=7 && projected.scopes[0].id.isEmpty() &&
            projected.scopes[1].id=="EditTimeline" && projected.scopes[3].id=="FirstCutTimeline" &&
            projected.scopes[5].id=="EditPage","scope list preserves native enum order after Application");
        model.clear();check(!projected.ids.isEmpty() && !projected.ids.begin().key().isValid(),"context-qualified indices invalidate after native-model rebuild");
    }
    for(const auto context:QList<QPair<int,int>>{{999,-1},{7,999}}) {
        NativeContextMemory memory;const auto registry=memory.registry();memory.add("action",context.first,context.second,"EditTimeline");
        const auto status=memory.snapshot(registry).status;
        check(status.contains("id=action") && status.contains("a="+QString::number(context.first)) &&
            status.contains("b="+QString::number(context.second)) && !status.contains("0x"),
            "unknown contexts fail with one bounded address-free diagnostic");
    }
    {
        NativeContextMemory memory;const auto registry=memory.registry();memory.add("action",7,-1,"FirstCutTimeline");
        check(!memory.snapshot(registry).status.isEmpty(),"context category must agree with the verified enum registry");
    }
    {
        NativeContextMemory memory;
        memory.map(memory.secondarySlot,0x1a000,0x30000,{{42,{"NativeExtensionScope",{}}},{43,{"NativeExtensionScope",{}}}},false);
        const auto registry=memory.registry();const auto record=memory.add("action",-1,42,{});
        const auto records=memory.snapshot(registry);
        check(registry.status.isEmpty() && records.status.isEmpty() &&
            records.records[record].id=="NativeExtensionScope.action" && records.records[record].context.label=="NativeExtensionScope",
            "secondary registry aliases are valid and a native stable name supplies absent display metadata");
    }
    {
        NativeContextMemory memory;const auto registry=memory.registry();
        auto header=memory.get<MapHeader>(0x19000);header.size=257;memory.put(0x19000,header);
        check(memory.registry().status.endsWith("primary/header"),"native registry count is bounded and reports the failing stage");
        check(!unchanged(memory.reader(),registry),"native registry replacement invalidates captured mappings");
    }
    {
        NativeContextMemory memory;auto header=memory.get<MapHeader>(0x19000);
        auto node=memory.get<MapNode>(header.root);node.left=header.root;memory.put(header.root,node);
        check(!memory.registry().status.isEmpty(),"cyclic native registry fails closed");
    }
    {
        NativeContextMemory memory;auto header=memory.get<MapHeader>(0x19000);
        auto node=memory.get<MapNode>(header.root);node.parent=0;memory.put(header.root,node);
        check(!memory.registry().status.isEmpty(),"registry node must belong to the captured parent chain");
    }
    {
        NativeContextMemory memory;const auto registry=memory.registry();
        const auto header=memory.get<MapHeader>(0x19000);const auto node=memory.get<MapNode>(header.root);
        memory.string(node.id,"ReplacedContext");
        check(!unchanged(memory.reader(),registry),"native context string replacement invalidates snapshot");
    }
    {
        NativeContextMemory memory;const auto header=memory.get<MapHeader>(0x19000);const auto root=memory.get<MapNode>(header.root);
        bool changed=false;
        memory.beforeRead=[&](Address address,std::size_t){if(!changed && address==root.id) {
            changed=true;auto after=header;--after.size;memory.put(0x19000,after);
        }};
        check(!memory.registry().status.isEmpty(),"registry mutation while copying native strings invalidates the entire capture");
    }
    check(diagnosticToken(QString(200,'x')+'\n').size()==96 && diagnosticToken("a\nb\tc")=="a?b?c",
        "diagnostic command tokens are bounded and cannot add control characters to log summaries");
}
}
