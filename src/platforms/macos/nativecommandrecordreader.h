// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QSet>
#include <QString>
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
    std::uint64_t flags;
    Address unknown28,unknown30,unknown38,persistentIndex;
    std::uint64_t tail;
};
static_assert(sizeof(Entry)==0x50,"verified ARM64 ActionEntry layout");
struct StringHeader {std::int32_t refs,size;std::uint32_t allocation,padding;std::int64_t offset;};
static_assert(sizeof(StringHeader)==24,"verified Qt 5 ARM64 string layout");
struct Identity {QString id,label;Entry entry{};};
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
inline bool copyString(const Reader &read,Address headerAddress,int limit,QString &result) {
    StringHeader header{};
    if(!aligned(headerAddress) || !read(headerAddress,&header,sizeof(header)) ||
       header.refs < -1 || header.size<1 || header.size>limit)return false;
    const auto capacity=header.allocation & 0x7fffffffU;
    if(capacity && capacity<=std::uint32_t(header.size))return false;
    if(header.offset>=0 && header.offset<std::int64_t(sizeof(StringHeader)))return false;
    Address text=0;
    if(!offsetAddress(headerAddress,header.offset,text) || text%alignof(ushort))return false;
    QVector<ushort> copied(header.size);
    if(!read(text,copied.data(),std::size_t(header.size)*sizeof(ushort)))return false;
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
inline Snapshot snapshot(const Reader &read,Address ownerAddress,Address expectedVtable,Address expectedModel) {
    Snapshot out;
    const auto fail=[&](const char *status){out.records.clear();out.nodes.clear();out.status=QString::fromLatin1(status);return out;};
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
           (!copyString(read,identity.entry.id,512,identity.id) ||
            !copyString(read,identity.entry.label,4096,identity.label)))return fail("native-command-string-invalid");
        out.records.insert(node.record,identity);previous=cursor;cursor=node.next;
    }
    if(cursor!=sentinel || previous!=out.owner.previous ||
       !unchanged(read,ownerAddress,out))return fail("native-command-list-changed");
    return out;
}
}
