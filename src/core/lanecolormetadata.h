// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolor.h"
#include <QJsonDocument>
#include <QMap>
#include <functional>

namespace Unbound {
// Read and replace one namespaced value on the current timeline. The native
// adapter supplies stable track keys and binds these callbacks to that timeline.
class LaneColorMetadata {
  public:
    using Read = std::function<std::optional<QByteArray>()>;
    using Replace = std::function<bool(const QByteArray &expected, const QByteArray &updated)>;
    struct Selection {
        std::optional<LaneColor> color;
        bool mixed = false;
    };

    LaneColorMetadata(Read read, Replace replace)
        : read(std::move(read)), replace(std::move(replace)) {}

    std::optional<Selection> inspect(const QStringList &keys) const {
        if (!validKeys(keys)) return {};
        const auto raw = read ? read() : std::nullopt;
        if (!raw) return {};
        const auto assignments = decode(*raw);
        if (!assignments) return {};
        Selection result;
        const auto first = assignments->constFind(keys.first());
        if (first != assignments->cend()) result.color = first.value();
        for (const auto &key : keys) {
            const auto value = assignments->constFind(key);
            if (bool(result.color) != (value != assignments->cend()) ||
                (result.color && value != assignments->cend() && result.color->json() != value.value().json()))
                return Selection{std::nullopt, true};
        }
        return result;
    }

    bool apply(const QStringList &keys, const std::optional<LaneColor> &color) const {
        if (!replace || !validKeys(keys) || (color && !LaneColor::decode(color->json())))
            return false;
        const auto raw = read ? read() : std::nullopt;
        if (!raw) return false;
        auto assignments = decode(*raw);
        if (!assignments) return false;
        bool modified = false;
        for (const auto &key : keys) {
            if (!color) {
                modified |= assignments->remove(key) != 0;
                continue;
            }
            const auto previous = assignments->constFind(key);
            if (previous == assignments->cend() || previous.value().json() != color->json()) {
                assignments->insert(key, *color);
                modified = true;
            }
        }
        if (!modified) return true;
        if (assignments->size() > maximumTracks) return false;
        QJsonObject rows;
        for (auto it = assignments->cbegin(); it != assignments->cend(); ++it)
            rows[it.key()] = it.value().json();
        const auto encoded = QJsonDocument(QJsonObject{{"schema", 1}, {"tracks", rows}})
                                 .toJson(QJsonDocument::Compact);
        return encoded.size() <= maximumBytes && replace(*raw, encoded);
    }

  private:
    using Assignments = QMap<QString, LaneColor>;
    static constexpr int maximumTracks = 512;
    static constexpr int maximumBytes = 256 * 1024;
    Read read;
    Replace replace;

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
    static std::optional<Assignments> decode(const QByteArray &raw) {
        Assignments result;
        if (raw.isEmpty()) return result;
        if (raw.size() > maximumBytes) return {};
        const auto root = QJsonDocument::fromJson(raw).object();
        if (root["schema"] != 1 || !root["tracks"].isObject()) return {};
        const auto rows = root["tracks"].toObject();
        if (rows.size() > maximumTracks) return {};
        for (auto it = rows.constBegin(); it != rows.constEnd(); ++it) {
            const auto lane = LaneColor::decode(it.value().toObject());
            if (!validKey(it.key()) || !lane) return {};
            result.insert(it.key(), *lane);
        }
        return result;
    }
};
} // namespace Unbound
