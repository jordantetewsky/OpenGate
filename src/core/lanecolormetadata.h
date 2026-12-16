// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolor.h"
#include <QJsonDocument>
#include <QMap>
#include <QUuid>
#include <functional>

namespace Unbound {
// Read and replace one namespaced value on the current timeline. The native
// adapter supplies stable track keys and binds these callbacks to that timeline.
class LaneColorMetadata {
  public:
    using Read = std::function<std::optional<QByteArray>()>;
    using Replace = std::function<bool(const QByteArray &expected, const QByteArray &updated)>;
    using Edit = std::function<std::optional<LaneColor>(std::optional<LaneColor>)>;
    using Assignments = QMap<QString, LaneColor>;
    using LiveTrackKeys = std::function<QSet<QString>()>;
    struct UnmatchedTint {
        QString key, label;
        LaneColor color;
    };
    struct Selection {
        std::optional<LaneColor> color;
        bool mixed = false;
        bool hasPaint = false;
        bool hasTexture = false;
    };

    LaneColorMetadata(Read read, Replace replace, LiveTrackKeys liveTrackKeys = {})
        : read(std::move(read)), replace(std::move(replace)), liveTrackKeys(std::move(liveTrackKeys)) {}

    QVector<UnmatchedTint> unmatchedTints() const {
        const auto document = load();
        const auto live = liveTrackKeys ? liveTrackKeys() : QSet<QString>{};
        if (!document || live.isEmpty()) return {};
        QVector<UnmatchedTint> result;
        const auto bindings = document->root["trackBindings"].toObject();
        for (auto it = document->assignments.cbegin(); it != document->assignments.cend(); ++it)
            if (!QUuid(it.key()).isNull() && !live.contains(it.key())) {
                const auto label = bindings[it.key()].toObject()["label"].toString();
                result.append({it.key(), label.isEmpty() ? it.key().left(8) : label, it.value()});
            }
        return result;
    }

    bool restoreUnmatched(const QString &source, const QString &target) const {
        if (!replace || !liveTrackKeys || QUuid(source).isNull() || QUuid(target).isNull()) return false;
        const auto raw = read ? read() : std::nullopt;
        auto document = raw ? decode(*raw) : std::nullopt;
        const auto live = liveTrackKeys();
        if (!document || !live.contains(target) || live.contains(source) ||
            !document->assignments.contains(source) || document->assignments.contains(target)) return false;
        auto rows = document->root["tracks"].toObject();
        const auto tint = rows.value(source).toObject();
        rows.remove(source);
        rows.insert(target, tint);
        document->root["tracks"] = rows;
        const auto encoded = QJsonDocument(document->root).toJson(QJsonDocument::Compact);
        return encoded.size() <= maximumBytes && replace(*raw, encoded);
    }

    std::optional<Assignments> snapshot() const {
        auto document = load();
        if (!document) return {};
        return std::move(document->assignments);
    }

    std::optional<Selection> inspect(const QStringList &keys) const {
        if (!validKeys(keys)) return {};
        const auto document = load();
        if (!document) return {};
        const auto &assignments = document->assignments;
        Selection result;
        const auto first = assignments.constFind(keys.first());
        if (first != assignments.cend()) result.color = first.value();
        for (const auto &key : keys) {
            const auto value = assignments.constFind(key);
            if (value != assignments.cend()) {
                result.hasPaint = true;
                result.hasTexture |= value->appearance().texture != "flat";
            }
            result.mixed |= bool(result.color) != (value != assignments.cend()) ||
                (result.color && value != assignments.cend() && result.color->json() != value.value().json());
        }
        if (result.mixed) result.color.reset();
        return result;
    }

    bool apply(const QStringList &keys, const std::optional<LaneColor> &color) const {
        return transform(keys, [color](auto) { return color; });
    }

    bool transform(const QStringList &keys, const Edit &edit) const {
        if (!replace || !edit || !validKeys(keys)) return false;
        const auto raw = read ? read() : std::nullopt;
        if (!raw) return false;
        auto document = decode(*raw);
        if (!document) return false;
        const auto &assignments = document->assignments;
        auto rows = document->root["tracks"].toObject();
        bool modified = false;
        for (const auto &key : keys) {
            const auto previous = assignments.constFind(key);
            const auto color = edit(previous == assignments.cend() ? std::nullopt
                : std::optional<LaneColor>{previous.value()});
            const auto next = color ? color->json() : QJsonObject{};
            if (color && !LaneColor::decode(next)) return false;
            if (!color && previous != assignments.cend()) {
                rows.remove(key);
                modified = true;
            } else if (color && (previous == assignments.cend() || previous.value().json() != next)) {
                rows.insert(key, next);
                modified = true;
            }
        }
        if (!modified) return true;
        if (rows.size() > maximumTracks) return false;
        document->root["tracks"] = rows;
        const auto encoded = QJsonDocument(document->root).toJson(QJsonDocument::Compact);
        return encoded.size() <= maximumBytes && replace(*raw, encoded);
    }

  private:
    struct Document {
        QJsonObject root;
        Assignments assignments;
    };
    static constexpr int maximumTracks = 512;
    static constexpr int maximumBytes = 256 * 1024;
    Read read;
    Replace replace;
    LiveTrackKeys liveTrackKeys;

    static bool validKey(const QString &key) {
        return !key.isEmpty() && key.size() <= 128 && key == key.trimmed();
    }
    static bool validKeys(const QStringList &keys) {
        if (keys.isEmpty() || keys.size() > maximumTracks) return false;
        QSet<QString> seen;
        for (const auto &key : keys) {
            if (!validKey(key) || seen.contains(key)) return false;
            seen.insert(key);
        }
        return true;
    }
    std::optional<Document> load() const {
        const auto raw = read ? read() : std::nullopt;
        return raw ? decode(*raw) : std::nullopt;
    }
    static std::optional<Document> decode(const QByteArray &raw) {
        if (raw.size() > maximumBytes) return {};
        Document result;
        result.root = raw.isEmpty() ? QJsonObject{{"schema", 1}, {"tracks", QJsonObject{}}}
                                    : QJsonDocument::fromJson(raw).object();
        if (result.root["schema"] != 1 || !result.root["tracks"].isObject()) return {};
        const auto rows = result.root["tracks"].toObject();
        if (rows.size() > maximumTracks) return {};
        for (auto it = rows.constBegin(); it != rows.constEnd(); ++it) {
            const auto lane = LaneColor::decode(it.value().toObject());
            if (!validKey(it.key()) || !lane) return {};
            result.assignments.insert(it.key(), *lane);
        }
        return result;
    }
};
} // namespace Unbound
