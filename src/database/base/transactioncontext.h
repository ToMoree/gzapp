#pragma once

#include "databaseresult.h"

#include <QSqlDatabase>

class Query;

namespace gz::database {

class TransactionContext final
{
public:
    TransactionContext();
    ~TransactionContext();

    TransactionContext(const TransactionContext&) = delete;
    TransactionContext& operator=(const TransactionContext&) = delete;

    [[nodiscard]] bool isActive() const noexcept;
    [[nodiscard]] DatabaseError error() const;
    [[nodiscard]] DatabaseWriteResult commit();
    void rollback();

private:
    friend class ::Query;

    [[nodiscard]] QSqlDatabase database() const;
    void recordFailure(DatabaseError error);

    QSqlDatabase m_database;
    QString m_connectionName;
    DatabaseError m_firstError;
    bool m_active = false;
};

} // namespace gz::database
