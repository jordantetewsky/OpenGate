// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "nativecommandrecordreader.h"
#include <QApplication>
#include <QThread>
#include <QPointer>
#include <QSet>

namespace Unbound::NativeCommandIdentity {
namespace Detail {
inline bool codeVerified() {
    // Reuse the shared exact-image cache, not a second hash owner.
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return false;
    static const bool matches=[&]{
        struct Range {std::uintptr_t address;std::size_t size;const char *hash;};
        const Range ranges[]{
            {0x10520798cULL,6104,"f41fb42a2ccc394ef7e7962ca094ac31ae654d7275c399cd161bc537155625ff"},
            {0x10520a5a0ULL,3700,"0a328d933cdf68da786b07858278b283c8f8a29b686b6abc5a7a94cb1b53cbbd"},
            {0x10520b414ULL,372,"9516e2f0cc38e20c96a38d92618143588803d14d4a3179a38b14184104878691"},
            {0x104d4b414ULL,15836,"3ac5c29ca1695589b608620bca6d41b86bc90c30bc7881710e408683c831cabb"},
            {0x104d64188ULL,912,"b6023799214f43c3b8b49fd18a094f0f5501591066ebce63112e15a23a26899b"},
            {0x104d6aab0ULL,288,"d1011658d35bd27d98a389fca3f1a467973524827ed85832223e410fa1b05c3b"},
            {0x105207010ULL,472,"7e3e358736726b822cca748ed8d971848881b3f23b9e9cf496842a9882997c11"},
            {0x10520b588ULL,3288,"6b5365580c577854d818dc3b57af077a43c239fc9d8f1c6abff6eee7e5a97d02"},
            {0x105209bc0ULL,712,"288cdbf00dff04f0af87d22a0393497fba09ca1e69e8040c659c43bcc0fb5f49"},
            {0x104d7571cULL,412,"9efca7717befabadf5834e4041c7496e49de8aacba9cee1be384c092d98b2cf9"}
        };
        for(const auto &range:ranges) {
            QByteArray code(int(range.size),Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(image.slide+range.address,code.data(),range.size) ||
               QCryptographicHash::hash(code,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }();
    return matches;
}
// Mapping uses only live Qt-owned indices; no private pointer escapes this scope.
inline Snapshot project(QAbstractItemModel *source,const MacNativeCommandRecords::Snapshot &records,
                        const MacNativeCommandRecords::Registry &registry={}) {
    if(!records.status.isEmpty())return {{},records.status};
    if(!registry.status.isEmpty())return {{},registry.status};
    Snapshot result;QHash<QString,std::uintptr_t> owners;
    result.scopes.append({{},QStringLiteral("Application")});
    QSet<QString> scopeIds{QString()};
    for(const auto &context:registry.primary)if(!context.id.isEmpty()) {
        result.scopes.append({context.id,context.label});scopeIds.insert(context.id);
    }
    QMap<QString,Context> additionalScopes;
    struct Parent {QModelIndex index;int depth;};QVector<Parent> pending{{{},0}};
    std::size_t nodes=0;
    while(!pending.isEmpty()) {
        const auto parent=pending.takeLast();const int rows=source->rowCount(parent.index);
        if(rows<0 || std::size_t(rows)>MacNativeCommandRecords::maximumEntries || parent.depth>64)
            return {{},"native-command-model-exceeds-limit"};
        for(int row=0;row<rows;++row) {
            if(++nodes>MacNativeCommandRecords::maximumEntries)return {{},"native-command-model-exceeds-limit"};
            const auto index=source->index(row,0,parent.index);if(!index.isValid())return {{},"native-command-model-invalid"};
            if(source->hasChildren(index)){pending.append({index,parent.depth+1});continue;}
            // Presentation aliases borrow a native record; its original index remains authoritative.
            if(index.data(Qt::UserRole+700).toBool())continue;
            const auto value=index.data(357);
            if(!value.isValid())continue; // Empty native categories have no ActionEntry.
            if(value.userType()!=QMetaType::ULongLong)return {{},"native-command-role-type-mismatch"};
            const auto record=records.records.constFind(std::uintptr_t(value.toULongLong()));
            if(record==records.records.end() || !record->entry.persistentIndex || record->id.isEmpty() ||
               record->label!=index.data(Qt::DisplayRole).toString())return {{},"native-command-row-record-mismatch"};
            // The native hierarchy may expose the same owned ActionEntry in
            // more than one category. Those are aliases, not competing IDs.
            const auto address=std::uintptr_t(value.toULongLong());
            if(owners.contains(record->id) && owners.value(record->id)!=address)
                return {{},"native-command-identity-ambiguous: "+MacNativeCommandRecords::diagnosticToken(record->id)+
                    " base="+MacNativeCommandRecords::diagnosticToken(record->baseId)+
                    " a="+QString::number(record->entry.contextA)+" b="+QString::number(record->entry.contextB)};
            owners.insert(record->id,address);result.ids.insert(QPersistentModelIndex(index),record->id);
            const Context context{record->context.id,record->context.label};
            result.contexts.insert(record->id,context);
            result.commands.insert(record->id,{record->id,record->baseId,context});
            if(!scopeIds.contains(context.id))additionalScopes.insert(context.id,context);
        }
    }
    for(const auto &context:additionalScopes)result.scopes.append(context);
    return result;
}
}
inline Snapshot snapshot(QAbstractItemModel *source) {
    if(!qApp || QThread::currentThread()!=qApp->thread())return {{},"native-command-requires-gui-thread"};
    if(!source || source->thread()!=qApp->thread() || QByteArray(source->metaObject()->className())!="QStandardItemModel")
        return {{},"native-command-model-unavailable"};
    const QPointer<QAbstractItemModel> model=source;const QPointer<QObject> owner=source->parent();
    if(!owner || owner->thread()!=qApp->thread() || QByteArray(owner->metaObject()->className())!="UiActionsEditorData")
        return {{},"native-command-owner-unavailable"};
    if(!Detail::codeVerified())return {{},"native-command-image-unverified"};
    const auto slide=MacNativeImageVerification::supportedImage().slide;
    if(std::uintptr_t(owner->metaObject())!=slide+0x11d4b0ef8ULL)return {{},"native-command-metaobject-mismatch"};
    const auto read=MacNativeImageVerification::copyMemory;
    const auto address=std::uintptr_t(owner.data());
    const auto registry=MacNativeCommandRecords::registry(read,slide+0x11dead7e8ULL,slide+0x11dead7e0ULL);
    if(!registry.status.isEmpty())return {{},registry.status};
    const auto records=MacNativeCommandRecords::snapshot(read,address,slide+0x11d4b1480ULL,std::uintptr_t(source),registry);
    if(!records.status.isEmpty())return {{},records.status};
    auto result=Detail::project(source,records,registry);
    if(!result.status.isEmpty())return result;
    if(!model || !owner || model->parent()!=owner || !MacNativeCommandRecords::unchanged(read,address,records) ||
       !MacNativeCommandRecords::unchanged(read,registry))
        return {{},"native-command-snapshot-changed"};
    for(auto it=result.ids.begin();it!=result.ids.end();++it) {
        if(!it.key().isValid() || it.key().model()!=source)return {{},"native-command-index-changed"};
        const auto record=records.records.constFind(std::uintptr_t(it.key().data(357).toULongLong()));
        if(record==records.records.end() || record->id!=it.value())return {{},"native-command-index-changed"};
    }
    return result;
}
}
