#include "presentation/model/projectsteplistmodel.h"

#include <utility>

namespace gz::presentation {
namespace {

bool sameStructure(const QList<ProjectStepItem> &left,
                   const QList<ProjectStepItem> &right)
{
    if (left.size() != right.size()) return false;
    for (qsizetype index = 0; index < left.size(); ++index) {
        if (left.at(index).stepId != right.at(index).stepId) return false;
    }
    return true;
}

} // namespace

ProjectStepListModel::ProjectStepListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ProjectStepListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant ProjectStepListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
            || static_cast<qsizetype>(index.row()) >= m_items.size()) {
        return {};
    }
    const ProjectStepItem &item = m_items.at(index.row());
    switch (role) {
    case StepIdRole: return item.stepId;
    case RoundLabelRole: return item.roundLabel;
    case InstructionRole:
    case Qt::DisplayRole: return item.instruction;
    case RoundIndexRole: return item.roundIndex;
    case StepIndexRole: return item.stepIndex;
    case RepeatTotalRole: return item.repeatTotal;
    case CurrentRole: return item.isCurrent;
    case CanStartRole: return item.canStart;
    case CanRestartRole: return item.canRestart;
    case ExecutionStatusRole:
        return item.executionStatus.has_value()
                ? static_cast<int>(*item.executionStatus) : -1;
    case HasElapsedTimeRole: return item.hasElapsedTime;
    case ElapsedMsRole: return item.elapsedMs;
    default: return {};
    }
}

QHash<int, QByteArray> ProjectStepListModel::roleNames() const
{
    return {
        {StepIdRole, QByteArrayLiteral("stepId")},
        {RoundLabelRole, QByteArrayLiteral("roundLabel")},
        {InstructionRole, QByteArrayLiteral("instruction")},
        {RoundIndexRole, QByteArrayLiteral("roundIndex")},
        {StepIndexRole, QByteArrayLiteral("stepIndex")},
        {RepeatTotalRole, QByteArrayLiteral("repeatTotal")},
        {CurrentRole, QByteArrayLiteral("isCurrent")},
        {CanStartRole, QByteArrayLiteral("canStart")},
        {CanRestartRole, QByteArrayLiteral("canRestart")},
        {ExecutionStatusRole, QByteArrayLiteral("executionStatus")},
        {HasElapsedTimeRole, QByteArrayLiteral("hasElapsedTime")},
        {ElapsedMsRole, QByteArrayLiteral("elapsedMs")},
    };
}

bool ProjectStepListModel::replaceItems(QList<ProjectStepItem> items)
{
    if (m_items == items) return false;
    if (sameStructure(m_items, items)) {
        m_items = std::move(items);
        if (!m_items.isEmpty()) {
            emit dataChanged(index(0, 0), index(rowCount() - 1, 0));
        }
        return true;
    }
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    return true;
}

} // namespace gz::presentation
