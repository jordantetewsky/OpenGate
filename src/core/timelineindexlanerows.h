// SPDX-License-Identifier: MIT
#pragma once
#include <QItemSelectionModel>
#include <QLabel>
#include <QRegularExpression>
#include <QMap>
#include <QSet>
#include <QTreeView>
#include <QUuid>
#include <optional>

namespace Unbound {
// Bind Index rows within the current timeline. Prefer exact native IDs. The
// fallback requires complete, matching track-number groups on both surfaces.
class TimelineIndexLaneRows {
  public:
    static QTreeView *viewFor(QWidget &widget) {
        for (auto parent = &widget; parent; parent = parent->parentWidget()) {
            if (parent->objectName() != "m_TrackList" || !parent->inherits("UiTrackList")) continue;
            for (auto section = parent->parentWidget(); section; section = section->parentWidget())
                if (section->objectName() == "pageTracks") return qobject_cast<QTreeView *>(parent);
        }
        return nullptr;
    }

    TimelineIndexLaneRows(const QTreeView &view, const QStringList &trackKeys,
                          const QMap<QString, QString> &currentTimelineNumbers = {})
        : model(view.model()) {
        if (!model || trackKeys.isEmpty()) return;
        const QSet<QString> known(trackKeys.cbegin(), trackKeys.cend());
        int numberColumn = -1;
        if (!currentTimelineNumbers.isEmpty())
            for (int column = 0; column < model->columnCount(view.rootIndex()); ++column)
                if (model->headerData(column, Qt::Horizontal).toString().trimmed() == "#") {
                    numberColumn = column;
                    break;
                }
        QVector<QModelIndex> parents{view.rootIndex()};
        QVector<QModelIndex> scanned;
        QMap<QString, int> counts;
        for (int parent = 0; parent < parents.size(); ++parent) {
            const auto root = parents.at(parent);
            for (int row = 0; row < model->rowCount(root); ++row) {
                if (scanned.size() >= 512) return;
                const auto index = model->index(row, 0, root);
                scanned.append(index);
                if (model->hasChildren(index)) parents.append(index);
                const auto label = numberForRow(view, index, numberColumn);
                if (!label.isEmpty()) ++counts[label];
            }
        }
        for (auto number = counts.cbegin(); number != counts.cend(); ++number)
            displayedNumbers.append(number.key());
        QSet<QString> verifiedGroups;
        for (const QString &group : {QString("A"), QString("V")}) {
            QSet<QString> expected, displayed;
            bool unique = true;
            for (auto it = currentTimelineNumbers.cbegin(); it != currentTimelineNumbers.cend(); ++it)
                if (it.key().startsWith(group)) expected.insert(it.key());
            for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
                if (!it.key().startsWith(group)) continue;
                displayed.insert(it.key());
                unique &= it.value() == 1;
            }
            if (unique && !expected.isEmpty() && displayed == expected) verifiedGroups.insert(group);
        }
        QSet<QString> ambiguous;
        for (const auto &index : scanned) {
            auto identities = idsForRow(index, known);
            const auto number = numberForRow(view, index, numberColumn);
            const auto displayed = verifiedGroups.contains(number.left(1))
                ? currentTimelineNumbers.value(number) : QString{};
            if (known.contains(displayed)) identities.insert(displayed);
            if (identities.size() != 1) {
                ambiguous.unite(identities);
                continue;
            }
            const auto key = *identities.cbegin();
            if (rows.contains(key)) ambiguous.insert(key);
            else rows.insert(key, index);
        }
        for (const auto &key : ambiguous) rows.remove(key);
    }

    int matchedTracks() const { return rows.size(); }
    QStringList numbers() const { return displayedNumbers; }

    QString keyFor(const QModelIndex &index) const {
        return index.isValid() ? rows.key(index.sibling(index.row(), 0)) : QString{};
    }

    std::optional<QStringList> selection(const QItemSelectionModel &selected) const {
        if (rows.isEmpty() || selected.model() != model) return {};
        QStringList keys;
        for (const auto &row : selected.selectedIndexes()) {
            const auto key = keyFor(row);
            if (key.isEmpty()) return {};
            if (!keys.contains(key)) keys.append(key);
        }
        return keys;
    }

    void showSelection(QItemSelectionModel &selection, const QStringList &keys) const {
        if (!this->selection(selection)) return;
        QItemSelection next;
        for (const auto &key : keys) {
            const auto index = rows.value(key);
            if (!index.isValid()) return;
            next.select(index, index);
        }
        selection.select(next, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }

  private:
    const QAbstractItemModel *model;
    QMap<QString, QModelIndex> rows;
    QStringList displayedNumbers;

    static QString numberForRow(const QTreeView &view, const QModelIndex &row, int column) {
        static const QRegularExpression number(QStringLiteral("^([AV])\\s*([1-9][0-9]*)$"));
        const auto normalize = [&](const QString &value) {
            const auto match = number.match(value.trimmed());
            return match.hasMatch() ? match.captured(1) + match.captured(2) : QString{};
        };
        const auto at = [&](int cellColumn) {
            const auto index = row.sibling(row.row(), cellColumn);
            for (const int role : {Qt::DisplayRole, Qt::AccessibleTextRole, Qt::EditRole}) {
                const auto value = normalize(index.data(role).toString());
                if (!value.isEmpty()) return value;
            }
            if (const auto cell = view.indexWidget(index)) {
                const auto label = qobject_cast<QLabel *>(cell);
                auto value = normalize(label ? label->text() : cell->accessibleName());
                if (!value.isEmpty()) return value;
                for (const auto text : cell->findChildren<QLabel *>()) {
                    const auto next = normalize(text->text());
                    if (next.isEmpty()) continue;
                    if (!value.isEmpty() && value != next) return QString{};
                    value = next;
                }
                return value;
            }
            return QString{};
        };
        if (column >= 0) {
            const auto value = at(column);
            if (!value.isEmpty()) return value;
        }
        // Resolve can render its red track badge beside the # cell. The
        // first three cells are stock channel controls and the number.
        QString found;
        for (int cellColumn = 0; cellColumn < qMin(3, row.model()->columnCount(row.parent())); ++cellColumn) {
            if (cellColumn == column) continue;
            const auto value = at(cellColumn);
            if (value.isEmpty()) continue;
            if (!found.isEmpty() && found != value) return {};
            found = value;
        }
        return found;
    }

    QSet<QString> idsForRow(const QModelIndex &index, const QSet<QString> &known) const {
        QSet<QString> identities;
        const int columns = qMin(32, model->columnCount(index.parent()));
        for (int column = 0; column < columns; ++column) {
            const auto values = model->itemData(index.sibling(index.row(), column));
            for (auto value = values.cbegin(); value != values.cend(); ++value) {
                if (value.key() < Qt::UserRole) continue;
                const auto id = QUuid(value->toString());
                if (id.isNull()) continue;
                const auto key = id.toString(QUuid::WithoutBraces);
                if (known.contains(key)) identities.insert(key);
            }
        }
        return identities;
    }
};
} // namespace Unbound
