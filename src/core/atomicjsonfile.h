// SPDX-License-Identifier: MIT
#pragma once
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

namespace Unbound {
// Shared atomic replacement mechanism; callers own schema, policy and errors.
class AtomicJsonFile {
public:
    static bool replace(const QString &path,const QByteArray &bytes) {
        QSaveFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit();
    }
    static bool write(const QString &path,const QJsonObject &object) {
        return replace(path,QJsonDocument(object).toJson());
    }
};
}
