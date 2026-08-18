#pragma once

#include "domain/completionsummary.h"

#include <QAbstractListModel>

namespace gz::presentation {

class CompletionSummaryListModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { SummaryIdRole = Qt::UserRole + 1, CompletedAtRole, TotalElapsedMsRole };
    Q_ENUM(Role)

    explicit CompletionSummaryListModel(QObject *parent = nullptr);
    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
    void replaceItems(QList<domain::CompletionSummary> items);

private:
    QList<domain::CompletionSummary> m_items;
};

} // namespace gz::presentation
