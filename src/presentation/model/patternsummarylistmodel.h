#pragma once

#include "presentation/model/homemodel.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QModelIndex>
#include <QVariant>

namespace gz::presentation {

class PatternSummaryListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        PatternIdRole = Qt::UserRole + 1,
        NameRole,
        StatusRole,
        CanStartRole,
        CreatedAtRole,
        UpdatedAtRole,
        HookSizeRole,
        YarnNameRole,
        YarnColorsRole,
        NotesRole,
        CoverUrlRole,
        StitchTextRole,
        InProgressRole,
        CompletionCountRole,
    };
    Q_ENUM(Role)

    explicit PatternSummaryListModel(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] bool replaceItems(QList<PatternSummaryItem> items);

private:
    QList<PatternSummaryItem> m_items;
};

} // namespace gz::presentation
