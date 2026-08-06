#pragma once

#include "application/textpatternparser.h"

#include <QAbstractListModel>
#include <QList>

namespace gz::presentation {

class TextParseIssueListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        CodeRole = Qt::UserRole + 1,
        MessageRole,
        RoundNumberRole,
        OffsetRole,
    };
    Q_ENUM(Role)

    explicit TextParseIssueListModel(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
    [[nodiscard]] bool replaceIssues(QList<application::TextParseIssue> issues);

private:
    QList<application::TextParseIssue> m_issues;
};

} // namespace gz::presentation
