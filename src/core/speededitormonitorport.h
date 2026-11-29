// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativecommandidentity.h"
#include <QJsonObject>
#include <QStringList>
#include <functional>
namespace Unbound::SpeedEditorMonitor {
// Pointer-free presentation snapshots. Reading or observing never executes input.
struct Mapping {
    QJsonObject profile;
    QHash<QString,QString> labels;
    NativeCommandIdentity::Context context;
    QStringList priority;
    QString reason;
};
struct Input {
    quint64 observationEpoch=0;
    QStringList held;
    QStringList activeCustomModes;
    QHash<QString,quint64> presses;
    quint64 wheelSequence=0;
    int wheelDirection=0;
    bool connected=false,known=false;
    QString reason;
};
struct Port {
    std::function<Mapping()> mapping;
    std::function<Input()> input;
    std::function<void(bool)> observing;
};
}
