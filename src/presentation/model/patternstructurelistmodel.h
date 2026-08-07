#pragma once

#include "domain/round.h"

#include <QAbstractListModel>
#include <QList>
#include <QSet>

namespace gz::presentation {

class PatternStructureListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        RoundIdRole = Qt::UserRole + 1,
        LabelRole,
        SourceTextRole,
        StepCountRole,
        StepsRole,
    };
    Q_ENUM(Role)

    explicit PatternStructureListModel(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] bool replaceRounds(QList<domain::Round> rounds,
                                     QSet<QString> invalidRoundIds = {});

private:
    QList<domain::Round> m_rounds;
    QSet<QString> m_invalidRoundIds;
};

} // namespace gz::presentation
