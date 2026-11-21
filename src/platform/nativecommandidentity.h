// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractItemModel>
#include <QHash>
#include <QPersistentModelIndex>
#include <QList>
#include <QString>
namespace Unbound::NativeCommandIdentity {
// Repeated IDs are permitted only for validated aliases of one command.
// The platform loader rejects competing records; callers retain each UI index.
struct Context {QString id,label;};
// Stable copied metadata, not a native action/record pointer. id is the saved
// identity (including context/alias); nativeId is the actual native action ID.
struct Command {
    QString id,nativeId;Context context;
    // Verified native catalog coordinates, distinct from the user binding scope.
    // Defaults keep loaders without native context evidence explicitly unavailable.
    int contextA=-1,contextB=-1;
};
struct Snapshot {
    QHash<QPersistentModelIndex,QString> ids;
    QString status;
    QHash<QString,Context> contexts{};
    QList<Context> scopes{};
    QHash<QString,Command> commands{};
};
}
#if defined(Q_OS_MAC) && defined(__arm64__)
#include "../platforms/macos/nativecommandidentity.h"
#else
#include "../platforms/windows/nativecommandidentity.h"
#endif
