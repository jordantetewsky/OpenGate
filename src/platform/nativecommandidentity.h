// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractItemModel>
#include <QHash>
#include <QPersistentModelIndex>
#include <QString>
namespace Unbound::NativeCommandIdentity {
// Repeated IDs are permitted only for validated aliases of one command.
// The platform loader rejects competing records; callers retain each UI index.
struct Snapshot {QHash<QPersistentModelIndex,QString> ids;QString status;};
}
#if defined(Q_OS_MAC) && defined(__arm64__)
#include "../platforms/macos/nativecommandidentity.h"
#else
#include "../platforms/windows/nativecommandidentity.h"
#endif
