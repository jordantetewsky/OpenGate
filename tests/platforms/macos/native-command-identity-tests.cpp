// SPDX-License-Identifier: MIT
#include "../../../src/platform/nativecommandidentity.h"
#include "../../../src/core/nativecommandcatalog.h"
#include "../../core/native-command-identity/memoryfixture.h"
#include "../../core/native-command-identity/contextchecks.h"
#include <QApplication>
#include <QStandardItemModel>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv);int failures=0;
    const auto check=[&](bool passed,const char *message){if(!passed){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    using Memory=OpenGateTest::NativeCommandMemory;
    using namespace Unbound;
    {
        Memory memory;const auto result=memory.snapshot();
        check(result.status.isEmpty() && result.records.size()==1 && result.records[0x3000].id=="timelineZoomIn",
            "valid owned ActionEntry copies stable command identity");
        memory.string(0x4000,"differentIdentity");
        check(result.records[0x3000].id=="timelineZoomIn","copied identity does not borrow native string storage");
    }
    {
        Memory memory;memory.blocks.remove(memory.entryAddress);
        check(!memory.snapshot().status.isEmpty(),"unreadable record fails closed");
    }
    {
        Memory memory;auto owner=memory.get<Memory::Owner>(memory.ownerAddress);owner.commandModel++;
        memory.put(memory.ownerAddress,owner);check(!memory.snapshot().status.isEmpty(),"foreign source model rejected");
    }
    {
        Memory memory;auto node=memory.get<Memory::Node>(memory.nodeAddress);node.previous=0;
        memory.put(memory.nodeAddress,node);check(!memory.snapshot().status.isEmpty(),"broken owner backlink rejected");
    }
    {
        Memory memory;auto owner=memory.get<Memory::Owner>(memory.ownerAddress);owner.count=2;
        auto node=memory.get<Memory::Node>(memory.nodeAddress);node.next=memory.nodeAddress;
        memory.put(memory.nodeAddress,node);memory.put(memory.ownerAddress,owner);
        check(!memory.snapshot().status.isEmpty() && memory.reads<20,"cyclic native list is bounded");
    }
    {
        Memory memory;auto owner=memory.get<Memory::Owner>(memory.ownerAddress);owner.count=MacNativeCommandRecords::maximumEntries+1;
        memory.put(memory.ownerAddress,owner);check(!memory.snapshot().status.isEmpty() && memory.reads==1,"excessive count rejected before traversal");
    }
    {
        Memory memory;auto owner=memory.get<Memory::Owner>(memory.ownerAddress);owner.count=0;
        owner.next=owner.previous=memory.ownerAddress+0x10;memory.put(memory.ownerAddress,owner);
        auto result=memory.snapshot();check(result.status.isEmpty() && result.records.isEmpty(),"rebuild-unlinked records do not remain readable identities");
    }
    {
        Memory memory;bool changed=false;
        memory.beforeRead=[&](Memory::Address address,std::size_t){
            if(address==0x4000 && !changed){changed=true;auto owner=memory.get<Memory::Owner>(memory.ownerAddress);owner.count=0;memory.put(memory.ownerAddress,owner);}
        };
        check(!memory.snapshot().status.isEmpty(),"owner changing during string capture invalidates snapshot");
    }
    {
        Memory memory;int count=0;
        memory.beforeRead=[&](Memory::Address address,std::size_t){
            if(address==0x4000 && ++count==2)memory.string(0x4000,"changedLength");
        };
        check(!memory.snapshot().status.isEmpty(),"changed QString header rejected");
    }
    {
        Memory memory;const auto result=memory.snapshot();
        auto node=memory.get<Memory::Node>(memory.nodeAddress);node.record=0x8000;memory.put(memory.nodeAddress,node);
        check(!MacNativeCommandRecords::unchanged(memory.reader(),memory.ownerAddress,result),"changed membership invalidates snapshot even with unchanged owner endpoints");
    }
    {
        Memory memory;const auto result=memory.snapshot();
        auto entry=memory.get<Memory::Entry>(memory.entryAddress);entry.id=0x8000;memory.put(memory.entryAddress,entry);
        check(!MacNativeCommandRecords::unchanged(memory.reader(),memory.ownerAddress,result),"reused record storage invalidates captured identity");
    }
    for(int size:{-1,0,513}) {
        Memory memory;auto block=memory.blocks[0x4000];std::memcpy(block.data()+4,&size,4);memory.blocks[0x4000]=block;
        check(!memory.snapshot().status.isEmpty(),"invalid identity string length rejected");
    }
    {
        Memory memory;memory.string(0x4000,QString(QChar(0xd800)));
        check(!memory.snapshot().status.isEmpty(),"unpaired UTF16 surrogate rejected");
    }
    {
        Memory memory;auto block=memory.blocks[0x4000];std::int64_t offset=std::numeric_limits<std::int64_t>::min();
        std::memcpy(block.data()+16,&offset,8);memory.blocks[0x4000]=block;
        check(!memory.snapshot().status.isEmpty(),"negative string offset underflow rejected");
        Memory::Address result=0;
        check(!MacNativeCommandRecords::offsetAddress(std::numeric_limits<Memory::Address>::max()-8,24,result),"positive offset overflow rejected");
    }
    {
        Memory memory;auto block=memory.blocks[0x4000];std::int64_t offset=-4096;
        std::memcpy(block.data()+16,&offset,8);
        // Separate raw-data storage is legal in Qt. Relocate header safely.
        memory.blocks[0x14000]=block.left(24);memory.blocks[0x13000]=block.mid(24);
        auto entry=memory.get<Memory::Entry>(memory.entryAddress);entry.id=0x14000;memory.put(memory.entryAddress,entry);
        check(memory.snapshot().status.isEmpty(),"valid negative QString raw-data offset supported without native dereference");
    }
    {
        Memory memory;const auto records=memory.snapshot();QStandardItemModel model;
        auto category=new QStandardItem("Timeline");model.appendRow(category);
        auto command=new QStandardItem("Zoom In");command->setData(QVariant::fromValue<qulonglong>(memory.entryAddress),357);category->appendRow(command);
        const auto result=NativeCommandIdentity::Detail::project(&model,records);
        const auto index=command->index();
        check(result.status.isEmpty() && result.ids.value(QPersistentModelIndex(index))=="timelineZoomIn","batch projection uses authoritative record identity and native label");
        command->setData(QVariant::fromValue<qulonglong>(0xbad0),357);
        check(!NativeCommandIdentity::Detail::project(&model,records).status.isEmpty(),"foreign pointer role fails membership validation");
        command->setData("timelineZoomIn",357);
        check(!NativeCommandIdentity::Detail::project(&model,records).status.isEmpty(),"invented QString pointer role is rejected");
        command->setData(QVariant::fromValue<qulonglong>(memory.entryAddress),357);
        command->setText("Unrelated label");
        check(!NativeCommandIdentity::Detail::project(&model,records).status.isEmpty(),"role membership with a mismatched row label is rejected");
        command->setText("Zoom In");
        auto duplicate=command->clone();category->appendRow(duplicate);
        const auto aliases=NativeCommandIdentity::Detail::project(&model,records);
        check(aliases.status.isEmpty() && aliases.ids.size()==2,"two native rows referencing the same owned record remain assignable aliases");
        NativeCommandCatalog catalog(nullptr,[&](QAbstractItemModel *source){return NativeCommandIdentity::Detail::project(source,records);});
        catalog.bind(&model);
        check(catalog.available() && catalog.identity(command->index())==catalog.identity(duplicate->index()) &&
            catalog.label("timelineZoomIn")=="Zoom In","shared catalog retains both validated alias indices and one label");
        check(catalog.command("timelineZoomIn").id=="timelineZoomIn" &&
            catalog.command("timelineZoomIn").nativeId=="timelineZoomIn" && catalog.command("missing").id.isEmpty(),
            "catalog exports verified descriptors and does not invent unknown identities");
        auto competing=records;competing.records.insert(0x9000,records.records.value(memory.entryAddress));
        duplicate->setData(QVariant::fromValue<qulonglong>(0x9000),357);
        check(!NativeCommandIdentity::Detail::project(&model,competing).status.isEmpty(),"different native records with the same identity still fail closed");
        model.clear();check(!result.ids.begin().key().isValid(),"returned Qt index invalidates on model destruction/reset");
        check(catalog.commandDescriptors().isEmpty(),"model reset clears executable command descriptors immediately");
    }
    {
        QStandardItemModel unrelated;
        check(!NativeCommandIdentity::snapshot(&unrelated).status.isEmpty(),"public adapter rejects an unrelated model before private memory reads");
    }
    OpenGateTest::checkNativeContexts(check);
    std::printf("native command identity failures=%d\n",failures);return failures?1:0;
}
