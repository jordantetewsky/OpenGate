// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/nativecommandrecordreader.h"
#include <QMap>
namespace OpenGateTest {
struct NativeCommandMemory {
    using Address=Unbound::MacNativeCommandRecords::Address;
    using Owner=Unbound::MacNativeCommandRecords::Owner;
    using Node=Unbound::MacNativeCommandRecords::Node;
    using Entry=Unbound::MacNativeCommandRecords::Entry;
    using StringHeader=Unbound::MacNativeCommandRecords::StringHeader;
    QMap<Address,QByteArray> blocks;
    Address ownerAddress=0x1000,nodeAddress=0x2000,entryAddress=0x3000;
    Address expectedVtable=0x9000,expectedModel=0xa000;
    mutable std::size_t reads=0;
    std::function<void(Address,std::size_t)> beforeRead;
    template<class T> void put(Address address,const T &value) {
        blocks[address]=QByteArray(reinterpret_cast<const char *>(&value),sizeof(value));
    }
    template<class T> T get(Address address) const {
        T value{};const auto data=blocks.value(address);if(data.size()==int(sizeof(value)))std::memcpy(&value,data.constData(),sizeof(value));return value;
    }
    void string(Address address,const QString &value) {
        StringHeader header{1,value.size(),std::uint32_t(value.size()+1),0,24};
        QByteArray bytes(reinterpret_cast<const char *>(&header),sizeof(header));
        bytes.append(reinterpret_cast<const char *>(value.utf16()),value.size()*2);blocks[address]=bytes;
    }
    NativeCommandMemory() {
        Owner owner{};owner.vtable=expectedVtable;owner.previous=nodeAddress;owner.next=nodeAddress;
        owner.count=1;owner.commandModel=expectedModel;put(ownerAddress,owner);
        put(nodeAddress,Node{ownerAddress+0x10,ownerAddress+0x10,entryAddress});
        Entry entry{};entry.id=0x4000;entry.label=0x5000;entry.persistentIndex=0x6000;
        entry.category=0x7000;entry.auxiliary=0x8000;entry.contextA=entry.contextB=-1;put(entryAddress,entry);
        string(entry.id,"timelineZoomIn");string(entry.label,"Zoom In");
        string(entry.category,"view");string(entry.auxiliary,{});
    }
    bool read(Address address,void *out,std::size_t size) const {
        ++reads;if(beforeRead)beforeRead(address,size);
        if(!size || size>65536)return false;
        for(auto it=blocks.begin();it!=blocks.end();++it)if(address>=it.key() && address-it.key()<=std::size_t(it->size()) &&
            size<=std::size_t(it->size())-(address-it.key())) {
            std::memcpy(out,it->constData()+address-it.key(),size);return true;
        }
        return false;
    }
    Unbound::MacNativeCommandRecords::Reader reader() const {
        return [this](Address address,void *out,std::size_t size){return read(address,out,size);};
    }
    auto snapshot(const Unbound::MacNativeCommandRecords::Registry &registry={}) const {
        return Unbound::MacNativeCommandRecords::snapshot(reader(),ownerAddress,expectedVtable,expectedModel,registry);
    }
};
}
