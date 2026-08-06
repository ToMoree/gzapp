#include "presentation/model/patternsummarylistmodel.h"

#include <utility>

namespace gz::presentation {

PatternSummaryListModel::PatternSummaryListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int PatternSummaryListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant PatternSummaryListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
            || static_cast<qsizetype>(index.row()) >= m_items.size()) {
        return {};
    }

    const PatternSummaryItem &item = m_items.at(index.row());
    switch (role) {
    case PatternIdRole:
        return item.patternId;
    case NameRole:
    case Qt::DisplayRole:
        return item.name;
    case StatusRole:
        return static_cast<int>(item.status);
    case CanStartRole:
        return item.canStart;
    case CreatedAtRole:
        return item.createdAt;
    case UpdatedAtRole:
        return item.updatedAt;
    default:
        return {};
    }
}

QHash<int, QByteArray> PatternSummaryListModel::roleNames() const
{
    return {
        {PatternIdRole, QByteArrayLiteral("patternId")},
        {NameRole, QByteArrayLiteral("name")},
        {StatusRole, QByteArrayLiteral("status")},
        {CanStartRole, QByteArrayLiteral("canStart")},
        {CreatedAtRole, QByteArrayLiteral("createdAt")},
        {UpdatedAtRole, QByteArrayLiteral("updatedAt")},
    };
}

bool PatternSummaryListModel::replaceItems(QList<PatternSummaryItem> items)
{
    if (m_items == items) {
        return false;
    }
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    return true;
}

} // namespace gz::presentation
