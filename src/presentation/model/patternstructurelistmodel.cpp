#include "presentation/model/patternstructurelistmodel.h"

#include <QVariantList>
#include <QVariantMap>

#include <utility>

namespace gz::presentation {
namespace {

QVariantList stepValues(const QList<domain::Step> &steps)
{
    QVariantList values;
    values.reserve(steps.size());
    for (const domain::Step &step : steps) {
        values.append(QVariantMap{
            {QStringLiteral("stepId"), step.id},
            {QStringLiteral("instruction"), step.instruction},
            {QStringLiteral("repeatTotal"), step.repeatTotal},
        });
    }
    return values;
}

} // namespace

PatternStructureListModel::PatternStructureListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int PatternStructureListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rounds.size());
}

QVariant PatternStructureListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
            || static_cast<qsizetype>(index.row()) >= m_rounds.size()) {
        return {};
    }
    const domain::Round &round = m_rounds.at(index.row());
    switch (role) {
    case RoundIdRole:
        return round.id;
    case LabelRole:
    case Qt::DisplayRole:
        return round.label;
    case SourceTextRole:
        return round.sourceText;
    case StepCountRole:
        return round.steps.size();
    case StepsRole:
        return stepValues(round.steps);
    default:
        return {};
    }
}

QHash<int, QByteArray> PatternStructureListModel::roleNames() const
{
    return {
        {RoundIdRole, QByteArrayLiteral("roundId")},
        {LabelRole, QByteArrayLiteral("label")},
        {SourceTextRole, QByteArrayLiteral("sourceText")},
        {StepCountRole, QByteArrayLiteral("stepCount")},
        {StepsRole, QByteArrayLiteral("steps")},
    };
}

bool PatternStructureListModel::replaceRounds(QList<domain::Round> rounds)
{
    if (m_rounds == rounds) {
        return false;
    }
    beginResetModel();
    m_rounds = std::move(rounds);
    endResetModel();
    return true;
}

} // namespace gz::presentation
