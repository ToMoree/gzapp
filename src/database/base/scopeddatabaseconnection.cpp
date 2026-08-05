#include "database/base/scopeddatabaseconnection.h"

#include "database/base/dbconnectionpool.h"

#include <QSqlError>

namespace gz::database {

ScopedDatabaseConnection::ScopedDatabaseConnection()
    : m_database(DB_CNT_POOL->getSqlDatabase())
{
}

ScopedDatabaseConnection::~ScopedDatabaseConnection()
{
    const QString connectionName = m_database.connectionName();
    m_database = {};
    DB_CNT_POOL->release(connectionName);
}

bool ScopedDatabaseConnection::isOpen() const noexcept
{
    return m_database.isValid() && m_database.isOpen();
}

QString ScopedDatabaseConnection::errorText() const
{
    return m_database.lastError().text();
}

QSqlDatabase &ScopedDatabaseConnection::database() noexcept
{
    return m_database;
}

} // namespace gz::database
