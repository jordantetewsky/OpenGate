// SPDX-License-Identifier: MIT
#pragma once
#include <QByteArray>
#include <QPointer>
#include <QWidget>
#include <QGraphicsObject>
#include <QObject>
#include <QString>
#include <QVector>
#include <functional>
#include <optional>

class QWidget;
namespace Unbound {
// Native document boundary, not another assignment store or Undo stack. A read
// copies the current native record; commit must submit one host history event.
class ClipColorAssignmentBackend : public QObject {
  public:
    using QObject::QObject;
    struct Read {
        bool available = false, present = false;
        QByteArray bytes;
        QString nativeColor;
        bool needsNativeRecord = false;
        QString failureReason{};
        QByteArray inheritedPaint{};
    };
    struct Edit {
        QGraphicsObject *clip = nullptr;
        Read before;
        bool present = false;
        QByteArray bytes;
        QString nativeColor;
    };
    struct Selection {
        using Apply = std::function<bool(const QByteArray &, const QString &, const QString &)>;
        QVector<Read> records;
        Apply apply;
        QPointer<QWidget> surface;
        std::function<bool()> valid;
        std::function<bool(const struct ColorPreset *)> preview;
        bool sourceDefault = false;
    };
    virtual std::optional<Selection> documentSelection(QWidget *) { return {}; }
    virtual bool isActive() const { return true; }
    virtual Read read(QGraphicsObject *clip) = 0;
    virtual bool commit(const QVector<Edit> &edits, const QString &label) = 0;
};
} // namespace Unbound
