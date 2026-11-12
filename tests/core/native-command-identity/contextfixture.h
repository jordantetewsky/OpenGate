// SPDX-License-Identifier: MIT
#pragma once
#include "memoryfixture.h"
namespace OpenGateTest {
struct NativeContextMemory : NativeCommandMemory {
    using Context=Unbound::MacNativeCommandRecords::Context;
    using MapHeader=Unbound::MacNativeCommandRecords::MapHeader;
    using MapNode=Unbound::MacNativeCommandRecords::MapNode;
    Address primarySlot=0x18000,secondarySlot=0x18008,nextString=0x40000,nextRecord=0x200000;
    Address storeString(const QString &text) {const auto result=nextString;nextString+=0x2000;string(result,text);return result;}
    void map(Address slot,Address data,Address firstNode,const QMap<int,Context> &values,bool primary) {
        put(slot,data);MapHeader header{};header.refs=1;header.size=values.size();
        const auto keys=values.keys();
        const auto build=[&](const auto &self,int begin,int end,Address parent)->Address {
            if(begin==end)return 0;
            const int middle=(begin+end)/2;const Address address=firstNode+Address(middle)*0x100;
            MapNode node{};node.parent=parent|1;node.key=keys[middle];
            node.left=self(self,begin,middle,address);node.right=self(self,middle+1,end,address);
            node.id=storeString(values[node.key].id);
            node.value=primary?storeString(values[node.key].label):1;
            const QByteArray bytes(reinterpret_cast<const char *>(&node),primary?56:48);blocks[address]=bytes;
            return address;
        };
        header.root=build(build,0,keys.size(),data+8);header.first=keys.isEmpty()?0:firstNode;put(data,header);
    }
    NativeContextMemory() {
        map(primarySlot,0x19000,0x20000,{{-1,{{},{}}},{7,{"EditTimeline","Edit Timeline"}},
            {20,{"ColorTimelinePanel","Color Timeline Panel"}},{33,{"FirstCutTimeline","Cut Timeline"}},
            {34,{"KeyframeEditorWidget","Keyframe Editor Widget"}},{0x40000,{"EditPage","Edit Page"}}},true);
        map(secondarySlot,0x1a000,0x30000,{{0x40000,{"EditPage",{}}}},false);
    }
    auto registry() const {return Unbound::MacNativeCommandRecords::registry(reader(),primarySlot,secondarySlot);}
    Address add(const QString &id,int a,int b,const QString &category,const QString &alias={},const QString &label="Show Curve") {
        const Address record=nextRecord,node=nextRecord+0x100;nextRecord+=0x200;
        Entry entry{};entry.id=storeString(id);entry.label=storeString(label);entry.category=storeString(category);
        entry.auxiliary=storeString(alias);entry.contextA=a;entry.contextB=b;entry.persistentIndex=0x6000;
        put(record,entry);
        auto owner=get<Owner>(ownerAddress);auto previous=get<Node>(owner.previous);previous.next=node;put(owner.previous,previous);
        put(node,Node{owner.previous,ownerAddress+0x10,record});owner.previous=node;++owner.count;put(ownerAddress,owner);
        return record;
    }
};
}
