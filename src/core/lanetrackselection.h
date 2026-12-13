// SPDX-License-Identifier: MIT
#pragma once
#include <QSet>
#include <QStringList>

namespace Unbound {
// A selection within one timeline, using stable track keys in displayed order.
// The page adapter resolves header hits and leaves clip selection to Resolve.
class LaneTrackSelection {
  public:
    void setTrackOrder(QStringList order) {
        tracks.clear();
        QSet<QString> seen;
        for (const auto &key : order)
            if (!key.isEmpty() && !seen.contains(key)) {
                seen.insert(key);
                tracks.append(key);
            }
        selected.intersect(seen);
        if (!seen.contains(anchor))
            anchor.clear();
    }

    void click(const QString &key, bool toggle = false, bool range = false) {
        const int index = tracks.indexOf(key);
        if (index < 0) return;
        const int start = tracks.indexOf(anchor);
        if (range && start >= 0) {
            if (!toggle) selected.clear();
            const int end = qMax(start, index);
            for (int i = qMin(start, index); i <= end; ++i)
                selected.insert(tracks.at(i));
            return;
        }
        if (!toggle) selected.clear();
        if (toggle && selected.contains(key))
            selected.remove(key);
        else
            selected.insert(key);
        anchor = key;
    }

    bool contextClick(const QString &key) {
        if (!tracks.contains(key)) return false;
        if (!selected.contains(key)) click(key);
        return true;
    }

    void replace(const QStringList &keys, const QString &current) {
        selected = QSet<QString>(keys.cbegin(), keys.cend());
        const QSet<QString> known(tracks.cbegin(), tracks.cend());
        selected.intersect(known);
        anchor = selected.contains(current) ? current : QString{};
    }

    QStringList order() const { return tracks; }

    void clear() {
        selected.clear();
        anchor.clear();
    }

    bool contains(const QString &key) const { return selected.contains(key); }

    bool onlyContains(const QString &key) const {
        return selected.size() == 1 && contains(key);
    }

    QStringList keys() const {
        QStringList result;
        for (const auto &key : tracks)
            if (selected.contains(key))
                result.append(key);
        return result;
    }

  private:
    QStringList tracks;
    QSet<QString> selected;
    QString anchor;
};
} // namespace Unbound
