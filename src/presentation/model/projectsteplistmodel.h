#pragma once

#include "presentation/model/projectexecutionmodel.h"

#include <QAbstractListModel>
#include <QList>

namespace gz::presentation {

class ProjectStepListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        StepIdRole = Qt::UserRole + 1,
        RoundLabelRole,
        InstructionRole,
        RoundIndexRole,
        StepIndexRole,
        RepeatTotalRole,
        CurrentRole,
        CanStartRole,
        CanRestartRole,
        ExecutionStatusRole,
        HasElapsedTimeRole,
        ElapsedMsRole,
    };
    Q_ENUM(Role)

    explicit ProjectStepListModel(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
    [[nodiscard]] bool replaceItems(QList<ProjectStepItem> items);

private:
    QList<ProjectStepItem> m_items;
};

} // namespace gz::presentation
