#pragma once

#include "presentation/model/homemodel.h"

#include <QAbstractListModel>

namespace gz::presentation {

class ProjectSummaryListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        ProjectIdRole = Qt::UserRole + 1,
        PatternIdRole,
        PatternNameRole,
        CurrentInstructionRole,
        ProgressPercentRole,
        StatusRole,
        UpdatedAtRole,
        CoverUrlRole,
    };
    Q_ENUM(Role)

    explicit ProjectSummaryListModel(QObject *parent = nullptr);
    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
    [[nodiscard]] bool replaceItems(QList<ProjectSummaryItem> items);

private:
    QList<ProjectSummaryItem> m_items;
};

} // namespace gz::presentation
