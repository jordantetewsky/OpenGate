// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>

namespace Unbound::MacNativeCommandRecords {
// Bounded decoder of the verified ARM64 editor's owned ActionEntry list. It
// copies strings through an injected reader and never dereferences native data.
using Address=std::uintptr_t;
using Reader=std::function<bool(Address,void *,std::size_t)>;
inline constexpr std::size_t maximumEntries=32768;
struct Owner {
    Address vtable,privateData,previous,next,count,unknown28,unknown30,unknown38;
    Address keyModel,categoryModel,commandModel;
};
static_assert(sizeof(Owner)==0x58,"verified ARM64 owner layout");
struct Node {Address previous,next,record;};
struct Entry {
    Address category,label,auxiliary,id;
    std::int32_t contextA,contextB;
    Address unknown28,unknown30,unknown38,persistentIndex;
    std::uint64_t tail;
};
static_assert(sizeof(Entry)==0x50,"verified ARM64 ActionEntry layout");
struct StringHeader {std::int32_t refs,size;std::uint32_t allocation,padding;std::int64_t offset;};
static_assert(sizeof(StringHeader)==24,"verified Qt 5 ARM64 string layout");
struct Context {QString id,label;};
struct Registry {
    QMap<std::int32_t,Context> primary;
    QMap<std::int32_t,QString> secondary;
    QHash<Address,QByteArray> captured;
    QString status;
};
struct Identity {QString id,label,baseId,alias,category;Context context;Entry entry{};};
struct Snapshot {QHash<Address,Identity> records;QHash<Address,Node> nodes;Owner owner{};QString status;};
inline bool aligned(Address value) {return value && value%alignof(Address)==0;}
inline bool offsetAddress(Address base,std::int64_t delta,Address &result) {
    if(delta>=0) {
        const auto distance=std::uint64_t(delta);
        if(distance>std::numeric_limits<Address>::max()-base)return false;
        result=base+Address(distance);
    } else {
        const auto distance=std::uint64_t(-(delta+1))+1;
        if(distance>base)return false;
        result=base-Address(distance);
    }
    return result!=0;
}
inline bool sameOwner(const Owner &a,const Owner &b) {
    return a.vtable==b.vtable && a.privateData==b.privateData && a.previous==b.previous &&
        a.next==b.next && a.count==b.count && a.commandModel==b.commandModel;
}
inline bool copyString(const Reader &read,Address headerAddress,int limit,QString &result,bool allowEmpty=false) {
    StringHeader header{};
    if(!aligned(headerAddress) || !read(headerAddress,&header,sizeof(header)) ||
       header.refs < -1 || header.size<(allowEmpty?0:1) || header.size>limit)return false;
    const auto capacity=header.allocation & 0x7fffffffU;
    if(capacity && capacity<=std::uint32_t(header.size))return false;
    if(header.offset>=0 && header.offset<std::int64_t(sizeof(StringHeader)))return false;
    Address text=0;
    if(!offsetAddress(headerAddress,header.offset,text) || text%alignof(ushort))return false;
    QVector<ushort> copied(header.size);
    if(header.size && !read(text,copied.data(),std::size_t(header.size)*sizeof(ushort)))return false;
    StringHeader after{};
    if(!read(headerAddress,&after,sizeof(after)) ||
       std::memcmp(&header,&after,sizeof(header))!=0)return false;
    for(int i=0;i<copied.size();++i) {
        const auto c=copied[i];if(!c)return false;
        if(c>=0xd800 && c<=0xdbff) {
            if(++i>=copied.size() || copied[i]<0xdc00 || copied[i]>0xdfff)return false;
        } else if(c>=0xdc00 && c<=0xdfff)return false;
    }
    result=QString::fromUtf16(copied.constData(),copied.size());return true;
}
// Qt 5 ARM64 QMapDataBase and QMapNode<int,...> layouts. The two maps are
// reached only through verified image globals, never by scanning process memory.
struct MapHeader {std::int32_t refs,size;Address sentinelParent,root,sentinelRight,first;};
struct MapNode {Address parent,left,right;std::int32_t key,padding;Address id,value,extra;};
static_assert(sizeof(MapHeader)==40 && sizeof(MapNode)==56,"verified Qt map layout");
inline bool unchanged(const Reader &read,const Registry &registry) {
    for(auto it=registry.captured.begin();it!=registry.captured.end();++it) {
        QByteArray current(it->size(),Qt::Uninitialized);
        if(!read(it.key(),current.data(),std::size_t(current.size())) || current!=it.value())return false;
    }
    return true;
}
inline QString diagnosticToken(QString value) {
    value=value.left(96);
    for(auto &character:value)if(character.unicode()<32 || character.unicode()==127)character='?';
    return value;
}
inline Registry registry(const Reader &read,Address primarySlot,Address secondarySlot) {
    Registry result;QString stage;
    const Reader capture=[&](Address address,void *out,std::size_t size){
        if(!read(address,out,size))return false;
        const QByteArray bytes(static_cast<const char *>(out),int(size));
        if(result.captured.contains(address) && result.captured.value(address)!=bytes)return false;
        result.captured.insert(address,bytes);return true;
    };
    const auto readMap=[&](Address slot,bool primary){
        const auto name=primary?QStringLiteral("primary"):QStringLiteral("secondary");
        stage=name+"/header";
        Address data=0;MapHeader header{};
        if(!capture(slot,&data,sizeof(data)) || !aligned(data) || !capture(data,&header,sizeof(header)) ||
           header.refs < -1 || header.size<0 || header.size>256)return false;
        if(!header.size)return !header.root;
        Address sentinel=0;
        if(!offsetAddress(data,8,sentinel))return false;
        struct Visit {Address address,parent;std::int64_t minimum,maximum;int depth;};
        QVector<Visit> pending{{header.root,sentinel,std::numeric_limits<std::int32_t>::min()-1LL,
                              std::numeric_limits<std::int32_t>::max()+1LL,0}};
        QSet<Address> seen;QSet<QString> ids;Address first=0;std::int32_t firstKey=0;
        while(!pending.isEmpty()) {
            const auto visit=pending.takeLast();MapNode node{};
            stage=name+"/node ordinal="+QString::number(seen.size());
            if(visit.depth>32 || !aligned(visit.address) || seen.contains(visit.address) ||
               seen.size()>=header.size || !capture(visit.address,&node,primary?56:48))return false;
            stage=name+"/parent-or-order key="+QString::number(node.key);
            if((node.parent & ~Address(3))!=visit.parent || node.key<=visit.minimum || node.key>=visit.maximum)return false;
            seen.insert(visit.address);
            if(!first || node.key<firstKey){first=visit.address;firstKey=node.key;}
            Context context;
            stage=name+"/id key="+QString::number(node.key);
            if(!copyString(capture,node.id,512,context.id,node.key==-1))return false;
            stage=name+"/label key="+QString::number(node.key);
            if(primary && !copyString(capture,node.value,4096,context.label,node.key==-1))return false;
            stage=name+"/identity key="+QString::number(node.key)+" id="+diagnosticToken(context.id);
            if(node.key!=-1 && (context.id.isEmpty() || context.id=="Unknown" || (primary && ids.contains(context.id))))return false;
            ids.insert(context.id);
            if(primary)result.primary.insert(node.key,context);else result.secondary.insert(node.key,context.id);
            if(node.right)pending.append({node.right,visit.address,node.key,visit.maximum,visit.depth+1});
            if(node.left)pending.append({node.left,visit.address,visit.minimum,node.key,visit.depth+1});
        }
        stage=name+"/count-or-first";
        return seen.size()==header.size && first==header.first;
    };
    bool valid=readMap(primarySlot,true) && readMap(secondarySlot,false);
    if(valid){stage="empty-primary-or-changed";valid=!result.primary.isEmpty() && unchanged(read,result);}
    if(!valid) {
        result.primary.clear();result.secondary.clear();result.captured.clear();
        result.status="native-command-context-registry-invalid: "+stage;
    }
    return result;
}
inline bool qualify(Identity &identity,const Registry &registry) {
    const auto a=identity.entry.contextA,b=identity.entry.contextB;
    QStringList ids,labels;
    if(a!=-1 && (!registry.primary.contains(a) || registry.primary.value(a).id!=identity.category))return false;
    if(b!=-1) {
        const auto second=registry.secondary.constFind(b);
        const auto label=registry.primary.constFind(b);
        if(second==registry.secondary.end() || second->isEmpty())return false;
        ids.append(*second);labels.append(label==registry.primary.end()?*second:label->label);
    }
    if(a!=-1 && a!=b) {
        const auto first=registry.primary.constFind(a);
        if(first==registry.primary.end() || first->id.isEmpty() || identity.category!=first->id)return false;
        ids.append(first->id);labels.append(first->label);
    }
    identity.context={ids.join('.'),labels.isEmpty()?QStringLiteral("Application"):labels.join(QStringLiteral(" / "))};
    const auto command=identity.alias.isEmpty()?identity.baseId:identity.alias;
    if(command.isEmpty())return false;
    identity.id=identity.context.id.isEmpty()?command:identity.context.id+'.'+command;
    return true;
}
inline bool unchanged(const Reader &read,Address ownerAddress,const Snapshot &snapshot) {
    Owner after{};
    if(!read(ownerAddress,&after,sizeof(after)) || !sameOwner(snapshot.owner,after))return false;
    for(auto it=snapshot.nodes.begin();it!=snapshot.nodes.end();++it) {
        Node node{};
        if(!read(it.key(),&node,sizeof(node)) || std::memcmp(&node,&it.value(),sizeof(node))!=0)return false;
    }
    for(auto it=snapshot.records.begin();it!=snapshot.records.end();++it) {
        Entry entry{};
        if(!read(it.key(),&entry,sizeof(entry)) || std::memcmp(&entry,&it->entry,sizeof(entry))!=0)return false;
    }
    return true;
}
inline Snapshot snapshot(const Reader &read,Address ownerAddress,Address expectedVtable,Address expectedModel,const Registry &registry={}) {
    Snapshot out;
    const auto fail=[&](const QString &status){out.records.clear();out.nodes.clear();out.status=status;return out;};
    if(!aligned(ownerAddress) || !read(ownerAddress,&out.owner,sizeof(out.owner)) ||
       out.owner.vtable!=expectedVtable || out.owner.commandModel!=expectedModel)
        return fail("native-command-owner-mismatch");
    if(out.owner.count>maximumEntries)return fail("native-command-count-exceeds-limit");
    Address sentinel=0;
    if(!offsetAddress(ownerAddress,0x10,sentinel))return fail("native-command-owner-overflow");
    Address cursor=out.owner.next,previous=sentinel;
    QSet<Address> visited;
    for(Address count=0;count<out.owner.count;++count) {
        if(cursor==sentinel || !aligned(cursor) || visited.contains(cursor))return fail("native-command-list-invalid");
        visited.insert(cursor);Node node{};
        if(!read(cursor,&node,sizeof(node)) || node.previous!=previous || !aligned(node.record) ||
           out.records.contains(node.record))return fail("native-command-list-invalid");
        out.nodes.insert(cursor,node);
        Identity identity;
        if(!read(node.record,&identity.entry,sizeof(identity.entry)))return fail("native-command-record-unreadable");
        // Entries without a persistent index can be native context-only records.
        // They still belong to the snapshot, but may not be returned as rows.
        if(identity.entry.persistentIndex &&
           (!copyString(read,identity.entry.id,512,identity.baseId) ||
            !copyString(read,identity.entry.auxiliary,512,identity.alias,true) ||
            !copyString(read,identity.entry.category,512,identity.category,true) ||
            !copyString(read,identity.entry.label,4096,identity.label)))return fail("native-command-string-invalid");
        if(identity.entry.persistentIndex && !qualify(identity,registry))
            return fail(QStringLiteral("native-command-context-unresolved: id=%1 a=%2 b=%3 category=%4")
                .arg(diagnosticToken(identity.baseId)).arg(identity.entry.contextA).arg(identity.entry.contextB)
                .arg(diagnosticToken(identity.category)));
        out.records.insert(node.record,identity);previous=cursor;cursor=node.next;
    }
    if(cursor!=sentinel || previous!=out.owner.previous ||
       !unchanged(read,ownerAddress,out))return fail("native-command-list-changed");
    return out;
}
}
