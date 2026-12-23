// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QKeySequence>
#include <QSet>
#include <algorithm>

namespace Unbound {
// One order-independent chord identity and its native modifier layer.
struct KeyboardChord {
    QSet<int> keys;
    int modifiers = 0;
    static constexpr int modifierMask = int(Qt::KeyboardModifierMask) & ~int(Qt::KeypadModifier);
    static int physical(int key) {
        return key & ~modifierMask;
    }
    static bool modifierKey(int key) {
        return key == Qt::Key_Shift || key == Qt::Key_Control || key == Qt::Key_Alt || key == Qt::Key_Meta ||
               key == Qt::Key_AltGr;
    }
    QString id() const {
        auto sorted = keys.values();
        std::sort(sorted.begin(), sorted.end());
        QStringList parts;
        for (int key : sorted)
            parts.append(QString::number(key));
        return QString::number(modifiers) + ":" + parts.join(',');
    }
    QString label() const {
        auto sorted = keys.values();
        std::sort(sorted.begin(), sorted.end());
        QStringList parts;
        for (int key : sorted)
            parts.append(QKeySequence(key).toString(QKeySequence::NativeText));
        QString mods;
        if (modifiers & Qt::SHIFT)
            mods += QString::fromUtf8("⇧");
        if (modifiers & Qt::META)
            mods += QString::fromUtf8("⌃");
        if (modifiers & Qt::ALT)
            mods += QString::fromUtf8("⌥");
        if (modifiers & Qt::CTRL)
            mods += QString::fromUtf8("⌘");
        return (mods.isEmpty() ? QString() : mods + " ") + parts.join(" + ");
    }
    static KeyboardChord decode(const QString &id) {
        KeyboardChord result;
        bool ok = false;
        result.modifiers = id.section(':', 0, 0).toInt(&ok);
        if (!ok || (result.modifiers & ~modifierMask))
            return {};
        for (const auto &part : id.section(':', 1).split(',')) {
            const int key = part.toInt(&ok);
            if (!ok || !key || key == Qt::Key_unknown || modifierKey(key) || (key & modifierMask) ||
                QKeySequence(key).isEmpty())
                return {};
            result.keys.insert(key);
        }
        if (result.keys.size() < 2 || result.keys.size() > 8 || result.id() != id)
            return {};
        return result;
    }
};
// Exact native preset names own chord assignments and recognition defaults.
class KeyboardChordProfiles {
  public:
    static constexpr int defaultWindow = 100, defaultHold = 300, minWindow = 10, maxWindow = 250, minHold = 100,
                         maxHold = 1500;
    struct Layer {
        QJsonObject bindings;
        int window = defaultWindow, hold = defaultHold;
        bool operator==(const Layer &other) const {
            return bindings == other.bindings && window == other.window && hold == other.hold;
        }
        bool operator!=(const Layer &other) const {
            return !(*this == other);
        }
    };
    explicit KeyboardChordProfiles(QString file = settingsProfilePath("KeyboardChords.json")) : path(std::move(file)) {
        QFile f(path);
        if (!f.exists())
            return;
        if (!f.open(QIODevice::ReadOnly) || f.size() > 4 * 1024 * 1024) {
            failure = "Could not read chord profiles.";
            return;
        }
        QJsonParseError parse;
        const auto root = QJsonDocument::fromJson(f.readAll(), &parse).object();
        if (parse.error != QJsonParseError::NoError || root["version"] != 1 || !root["presets"].isObject()) {
            failure = "Invalid chord profiles.";
            return;
        }
        const auto data = root["presets"].toObject();
        for (auto it = data.begin(); it != data.end(); ++it)
            if (it.key().isEmpty() || it.key().size() > 512 || !validStored(it.value())) {
                failure = "Invalid chord profile.";
                return;
            }
        presets = data;
    }
    QString error() const {
        return failure;
    }
    Layer layer(const QString &preset) const {
        return decode(presets[preset].toObject());
    }
    QString save(const QString &preset, const Layer &value) {
        if (!failure.isEmpty())
            return failure;
        if (preset.isEmpty() || preset.size() > 512 || !valid(value))
            return "Invalid chord assignment or profile.";
        auto next = presets;
        next[preset] = encode(value);
        const auto bytes = QJsonDocument(QJsonObject{{"version", 1}, {"presets", next}}).toJson();
        if (bytes.size() > 4 * 1024 * 1024)
            return "Chord profiles exceed the file size limit.";
        if (!QDir().mkpath(QFileInfo(path).absolutePath()) || !AtomicJsonFile::replace(path, bytes))
            return "Could not save chord profile.";
        presets = next;
        return {};
    }
    static QJsonObject encode(const Layer &l) {
        return {{"bindings", l.bindings}, {"window", l.window}, {"hold", l.hold}};
    }
    static Layer decode(const QJsonObject &o) {
        return {o["bindings"].toObject(), o["window"].toInt(defaultWindow), o["hold"].toInt(defaultHold)};
    }
    static bool validStored(const QJsonValue &value) {
        if (!value.isObject())
            return false;
        const auto row = value.toObject();
        return row["bindings"].isObject() && validNumber(row["window"], minWindow, maxWindow) &&
               validNumber(row["hold"], minHold, maxHold) && valid(decode(row));
    }
    static bool valid(const Layer &l) {
        if (l.window < minWindow || l.window > maxWindow || l.hold < minHold || l.hold > maxHold)
            return false;
        for (auto it = l.bindings.begin(); it != l.bindings.end(); ++it) {
            if (KeyboardChord::decode(it.key()).keys.isEmpty() || !it.value().isObject())
                return false;
            const auto row = it.value().toObject(), assignments = row["assignments"].toObject();
            if (!validNumber(row["window"], minWindow, maxWindow) || !validNumber(row["hold"], minHold, maxHold) ||
                assignments.isEmpty())
                return false;
            for (auto a = assignments.begin(); a != assignments.end(); ++a) {
                const auto value = a.value().toObject();
                const auto behavior = value["behavior"].toString();
                if (a.key().size() > 512 || value["command"].toString().isEmpty() ||
                    value["command"].toString().size() > 2048 || !value["label"].isString() ||
                    (behavior != "press" && behavior != "hold" && behavior != "jog"))
                    return false;
            }
        }
        return true;
    }

  private:
    static bool validNumber(const QJsonValue &v, int minimum, int maximum) {
        return v.isDouble() && v.toDouble() == v.toInt() && v.toInt() >= minimum && v.toInt() <= maximum;
    }
    QString path, failure;
    QJsonObject presets;
};
// Draft and transferable copy survive recreation of the native editor.
class KeyboardChordDraft {
  public:
    explicit KeyboardChordDraft(KeyboardChordProfiles *owner = nullptr) : owner(owner) {}
    bool available() const {
        return owner && owner->error().isEmpty();
    }
    KeyboardChordProfiles::Layer &entry(const QString &preset) {
        if (!drafts.contains(preset) || !dirty(preset))
            drafts[preset] = owner ? owner->layer(preset) : KeyboardChordProfiles::Layer{};
        return drafts[preset];
    }
    bool dirty(const QString &preset) const {
        return owner && drafts.contains(preset) && drafts.value(preset) != owner->layer(preset);
    }
    QString save(const QString &preset) {
        if (!dirty(preset))
            return {};
        return owner->save(preset, drafts.value(preset));
    }
    void revert(const QString &preset) {
        drafts.remove(preset);
    }
    void copy(const QString &preset) {
        source = preset;
        clipboard = entry(preset);
    }
    bool canPaste(const QString &preset) const {
        return available() && !source.isEmpty() && !preset.isEmpty() && preset != source;
    }
    KeyboardChordProfiles::Layer copied() const {
        return clipboard;
    }
    static QString exportFile(const QString &path, const KeyboardChordProfiles::Layer &layer) {
        return AtomicJsonFile::write(
                   path, {{"version", 1}, {"type", "OpenGate Chords"}, {"layer", KeyboardChordProfiles::encode(layer)}})
                   ? QString()
                   : QString("Could not export chords.");
    }
    static QString importFile(const QString &path, KeyboardChordProfiles::Layer &layer) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly) || f.size() > 4 * 1024 * 1024)
            return "Could not read chords.";
        QJsonParseError parse;
        const auto doc = QJsonDocument::fromJson(f.readAll(), &parse).object();
        const auto candidate = KeyboardChordProfiles::decode(doc["layer"].toObject());
        if (parse.error != QJsonParseError::NoError || doc["version"] != 1 || doc["type"] != "OpenGate Chords" ||
            !KeyboardChordProfiles::validStored(doc["layer"]))
            return "Invalid chord export.";
        layer = candidate;
        return {};
    }

  private:
    KeyboardChordProfiles *owner;
    QHash<QString, KeyboardChordProfiles::Layer> drafts;
    QString source;
    KeyboardChordProfiles::Layer clipboard;
};
} // namespace Unbound
