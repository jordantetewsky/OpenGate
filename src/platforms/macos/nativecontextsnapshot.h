// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandrecordreader.h"

namespace Unbound::MacNativeContextSnapshot {
// Copies the native action manager's registered connectors and active context.
// No native methods, context selection, profile state or command invocation.
using Address=MacNativeCommandRecords::Address;
using Reader=MacNativeCommandRecords::Reader;
struct Connector { Address address=0,vtable=0,filter=0;int context=-1;bool active=false; };
struct Snapshot {
    Address manager=0,active=0;
    QList<Connector> connectors;
    QList<Address> before,after;
    MacNativeCommandRecords::Registry registry;
    QHash<Address,QByteArray> captured;
    QString reason;
    const Connector *find(Address address) const {
        for(const auto &connector:connectors)if(connector.address==address)return &connector;
        return nullptr;
    }
    bool contains(Address address) const {return address==active || before.contains(address) || after.contains(address);}
};
inline bool unchanged(const Reader &read,const Snapshot &snapshot) {
    if(!snapshot.reason.isEmpty())return false;
    for(auto it=snapshot.captured.begin();it!=snapshot.captured.end();++it) {
        QByteArray current(it->size(),Qt::Uninitialized);
        if(!read(it.key(),current.data(),std::size_t(current.size())) || current!=it.value())return false;
    }
    return MacNativeCommandRecords::unchanged(read,snapshot.registry);
}
inline Snapshot capture(const Reader &read,Address slide) {
    Snapshot out;std::size_t bytesRead=0;
    const Reader copy=[&](Address address,void *target,std::size_t size) {
        if(size>65536 || bytesRead+size>2*1024*1024 || !read(address,target,size))return false;
        bytesRead+=size;
        const QByteArray bytes(static_cast<const char *>(target),int(size));
        if(out.captured.contains(address) && out.captured.value(address)!=bytes)return false;
        out.captured.insert(address,bytes);return true;
    };
    const auto fail=[&](const char *reason){out.reason=reason;out.connectors.clear();return out;};
    Address holder=0;unsigned char initialized=0;
    // The native getter lazily constructs its singleton. Reading the initialized
    // holder avoids constructing a manager merely to inspect a profile.
    if(!copy(slide+0x11d2b2be0ULL,&holder,8) || !holder ||
       !copy(holder,&initialized,1) || !(initialized&1) ||
       !copy(holder+8,&out.manager,8) || !out.manager)
        return fail("native-context-manager-unavailable");
    Address data=0;
    if(!copy(out.manager+0x58,&data,8) || !data || !copy(out.manager+0x78,&out.active,8))
        return fail("native-context-manager-unreadable");
    struct HashHeader {
        Address next,buckets;int refs,size,nodeSize;short userBits,bits;int bucketCount;unsigned seed,flags,padding;
    } header{};
    struct HashNode {Address next;unsigned hash,padding;Address connector;};
    static_assert(sizeof(HashHeader)==48 && sizeof(HashNode)==24,"Qt 5 ARM64 QSet layout");
    if(!copy(data,&header,sizeof(header)) || header.refs < -1 || header.size<0 || header.size>1024 ||
       header.bucketCount<0 || header.bucketCount>8192 ||
       (header.size && (!header.buckets || header.nodeSize!=24 || !header.bucketCount)))
        return fail("native-context-registry-invalid");
    QSet<Address> nodes,owners;
    for(int bucket=0;bucket<header.bucketCount;++bucket) {
        Address cursor=0;
        if(!copy(header.buckets+Address(bucket)*8,&cursor,8))return fail("native-context-bucket-unreadable");
        while(cursor!=data) {
            HashNode node{};
            if(!cursor || nodes.contains(cursor) || nodes.size()>=header.size ||
               !copy(cursor,&node,sizeof(node)) || !node.connector || owners.contains(node.connector))
                return fail("native-context-registry-invalid");
            nodes.insert(cursor);owners.insert(node.connector);
            Connector connector;connector.address=node.connector;unsigned char active=0;
            if(!copy(node.connector,&connector.vtable,8) || !connector.vtable ||
               !copy(node.connector+0x28,&active,1) || active>1 ||
               !copy(node.connector+0x2c,&connector.context,4) ||
               !copy(node.connector+0x70,&connector.filter,8))return fail("native-context-connector-unreadable");
            connector.active=active;out.connectors.append(connector);cursor=node.next;
        }
    }
    if(nodes.size()!=header.size || (out.active && !owners.contains(out.active)))
        return fail("native-context-owner-unregistered");
    const auto copyList=[&](Address slot,QList<Address> &values) {
        struct ListHeader {int refs,allocated,begin,end;} list{};Address storage=0;
        if(!copy(slot,&storage,8) || !storage || !copy(storage,&list,sizeof(list)) || list.refs < -1 ||
           list.allocated<0 || list.allocated>1024 || list.begin<0 || list.end<list.begin || list.end>list.allocated)return false;
        for(int i=list.begin;i<list.end;++i) {
            Address value=0;
            if(!copy(storage+16+Address(i)*8,&value,8) || !owners.contains(value))return false;
            values.append(value);
        }
        return true;
    };
    if(out.active && (!copyList(out.active+0x58,out.before) || !copyList(out.active+0x60,out.after)))
        return fail("native-context-linked-owners-invalid");
    out.registry=MacNativeCommandRecords::registry(read,slide+0x11dead7e8ULL,slide+0x11dead7e0ULL);
    if(!out.registry.status.isEmpty())return fail("native-context-names-unavailable");
    if(!unchanged(read,out))return fail("native-context-snapshot-changed");
    return out;
}
}
