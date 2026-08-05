#include "transactioncontext.h"

#include "dbconnectionpool.h"

#include <QSqlError>

namespace gz::database {

TransactionContext::TransactionContext()
    : m_database(DB_CNT_POOL->getSqlDatabase())
{
    if (!m_database.isValid() || !m_database.isOpen()) {
        m_firstError = {DatabaseErrorCode::Connection,
                        QStringLiteral("Database connection is unavailable")};
        return;
    }

    m_connectionName = m_database.connectionName();
    if (!m_database.transaction()) {
        m_firstError = {DatabaseErrorCode::Transaction,
                        m_database.lastError().text()};
        return;
    }
    m_active = true;
}

TransactionContext::~TransactionContext()
{
    rollback();
    m_database = {};
    DB_CNT_POOL->release(m_connectionName);
}

bool TransactionContext::isActive() const noexcept
{
    return m_active;
}

DatabaseError TransactionContext::error() const
{
    return m_firstError;
}

DatabaseWriteResult TransactionContext::commit()
{
    if (!m_active) {
        const DatabaseError error = m_firstError.isError()
            ? m_firstError
            : DatabaseError{DatabaseErrorCode::Transaction,
                            QStringLiteral("Transaction is not active")};
        return DatabaseWriteResult::failed(error.code, error.message);
    }

    if (m_firstError.isError()) {
        m_database.rollback();
        m_active = false;
        return DatabaseWriteResult::failed(m_firstError.code, m_firstError.message);
    }

    if (!m_database.commit()) {
        recordFailure({DatabaseErrorCode::Transaction, m_database.lastError().text()});
        m_database.rollback();
        m_active = false;
        return DatabaseWriteResult::failed(m_firstError.code, m_firstError.message);
    }

    m_active = false;
    return DatabaseWriteResult::succeeded();
}

void TransactionContext::rollback()
{
    if (m_active) {
        m_database.rollback();
        m_active = false;
    }
}

QSqlDatabase TransactionContext::database() const
{
    return m_database;
}

void TransactionContext::recordFailure(DatabaseError error)
{
    if (!m_firstError.isError()) {
        m_firstError = std::move(error);
    }
}

} // namespace gz::database
