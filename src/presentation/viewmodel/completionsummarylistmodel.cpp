#include "presentation/viewmodel/completionsummarylistmodel.h"

#include <utility>

namespace gz::presentation {

CompletionSummaryListModel::CompletionSummaryListModel(QObject *parent)
    : QAbstractListModel(parent) {}

int CompletionSummaryListModel::rowCount(const QModelIndex &parent) const
{ return parent.isValid() ? 0 : static_cast<int>(m_items.size()); }

QVariant CompletionSummaryListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) return {};
    const auto &item = m_items.at(index.row());
    switch (role) {
    case SummaryIdRole: return item.id;
    case CompletedAtRole: return item.completedAt;
    case TotalElapsedMsRole: return item.totalElapsedMs;
    default: return {};
    }
}

QHash<int, QByteArray> CompletionSummaryListModel::roleNames() const
{
    return {{SummaryIdRole, QByteArrayLiteral("summaryId")},
            {CompletedAtRole, QByteArrayLiteral("completedAt")},
            {TotalElapsedMsRole, QByteArrayLiteral("totalElapsedMs")}};
}

void CompletionSummaryListModel::replaceItems(QList<domain::CompletionSummary> items)
{
    beginResetModel(); m_items = std::move(items); endResetModel();
}

} // namespace gz::presentation
