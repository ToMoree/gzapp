#include "presentation/model/projectsummarylistmodel.h"

#include <utility>

namespace gz::presentation {

ProjectSummaryListModel::ProjectSummaryListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ProjectSummaryListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant ProjectSummaryListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const ProjectSummaryItem &item = m_items.at(index.row());
    switch (role) {
    case ProjectIdRole: return item.projectId;
    case PatternIdRole: return item.patternId;
    case PatternNameRole:
    case Qt::DisplayRole: return item.patternName;
    case CurrentInstructionRole: return item.currentInstruction;
    case ProgressPercentRole: return item.progressPercent;
    case StatusRole: return static_cast<int>(item.status);
    case UpdatedAtRole: return item.updatedAt;
    case CoverUrlRole: return item.coverUrl;
    default: return {};
    }
}

QHash<int, QByteArray> ProjectSummaryListModel::roleNames() const
{
    return {{ProjectIdRole, QByteArrayLiteral("projectId")},
            {PatternIdRole, QByteArrayLiteral("patternId")},
            {PatternNameRole, QByteArrayLiteral("patternName")},
            {CurrentInstructionRole, QByteArrayLiteral("currentInstruction")},
            {ProgressPercentRole, QByteArrayLiteral("progressPercent")},
            {StatusRole, QByteArrayLiteral("projectStatus")},
            {UpdatedAtRole, QByteArrayLiteral("updatedAt")},
            {CoverUrlRole, QByteArrayLiteral("coverUrl")}};
}

bool ProjectSummaryListModel::replaceItems(QList<ProjectSummaryItem> items)
{
    if (m_items == items) return false;
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    return true;
}

} // namespace gz::presentation
