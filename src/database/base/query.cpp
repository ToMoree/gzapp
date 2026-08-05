#include "query.h"

#include "deleter.h"
#include "inserter.h"
#include "selector.h"
#include "transactioncontext.h"
#include "updater.h"

#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlIndex>
#include <QSqlQuery>
#include <QSqlRecord>

#include <utility>

using gz::database::DatabaseError;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseQueryResult;
using gz::database::SqlStatement;
using gz::database::TransactionContext;

struct Query::QueryPrivate
{
    QueryPrivate(QSqlDatabase database, bool ownsConnection,
                 TransactionContext* transaction, const QString& tableName,
                 const QString& primaryKey)
        : m_database(std::move(database))
        , m_ownsConnection(ownsConnection)
        , m_transaction(transaction)
        , m_tableName(tableName)
    {
        if (!m_database.isValid() || !m_database.isOpen()) {
            m_error = {DatabaseErrorCode::Connection,
                       QStringLiteral("Database connection is unavailable")};
            return;
        }

        m_primaryKey = primaryKey.isEmpty()
            ? m_database.primaryIndex(m_tableName).fieldName(0)
            : primaryKey;
        const QSqlRecord columns = m_database.record(m_tableName);
        for (int index = 0; index < columns.count(); ++index) {
            m_columnNames.append(columns.fieldName(index));
        }
    }

    QSqlDatabase m_database;
    bool m_ownsConnection = false;
    TransactionContext* m_transaction = nullptr;
    QString m_tableName;
    QString m_primaryKey;
    QStringList m_columnNames;
    QSqlError m_lastSqlError;
    DatabaseError m_error;
    qint64 m_rowsAffected = 0;
    bool m_legacyTransaction = false;
};

bool Query::LOG_QUERIES = false;

Query::Query(const QString& tableName, const QString& primaryKey)
    : m_impl(std::make_unique<QueryPrivate>(DB_CNT_POOL->getSqlDatabase(), true,
                                            nullptr, tableName, primaryKey))
{
}

Query::Query(TransactionContext& transaction, const QString& tableName,
             const QString& primaryKey)
    : m_impl(std::make_unique<QueryPrivate>(transaction.database(), false,
                                            &transaction, tableName, primaryKey))
{
}

Query::~Query()
{
    release();
}

Query::Query(Query&&) noexcept = default;

Query& Query::operator=(Query&& other) noexcept
{
    if (this != &other) {
        release();
        m_impl = std::move(other.m_impl);
    }
    return *this;
}

void Query::setQueryLoggingEnabled(bool enabled)
{
    LOG_QUERIES = enabled;
}

DatabaseQueryResult Query::execute(const SqlStatement& statement) const
{
    if (!m_impl->m_database.isValid() || !m_impl->m_database.isOpen()) {
        m_impl->m_error = {DatabaseErrorCode::Connection,
                           QStringLiteral("Database connection is unavailable")};
        return DatabaseQueryResult::failed(m_impl->m_error.code,
                                           m_impl->m_error.message);
    }
    if (m_impl->m_transaction) {
        if (!m_impl->m_transaction->isActive()) {
            const DatabaseError transactionError = m_impl->m_transaction->error();
            const DatabaseError error = transactionError.isError()
                ? transactionError
                : DatabaseError{DatabaseErrorCode::Transaction,
                                QStringLiteral("Transaction is not active")};
            m_impl->m_error = error;
            return DatabaseQueryResult::failed(error.code, error.message);
        }
        if (m_impl->m_transaction->error().isError()) {
            m_impl->m_error = m_impl->m_transaction->error();
            return DatabaseQueryResult::failed(m_impl->m_error.code,
                                               m_impl->m_error.message);
        }
    }

    QSqlQuery query(m_impl->m_database);
    if (!query.prepare(statement.sql)) {
        m_impl->m_lastSqlError = query.lastError();
    } else {
        for (const QVariant& binding : statement.bindings) {
            query.addBindValue(binding);
        }
        query.exec();
        m_impl->m_lastSqlError = query.lastError();
    }

    if (LOG_QUERIES) {
        qDebug() << statement.sql << statement.bindings;
    }

    if (m_impl->m_lastSqlError.isValid()) {
        const DatabaseError error{DatabaseErrorCode::Query,
                                  m_impl->m_lastSqlError.text()};
        if (!m_impl->m_error.isError() || !m_impl->m_legacyTransaction) {
            m_impl->m_error = error;
        }
        if (m_impl->m_transaction) {
            m_impl->m_transaction->recordFailure(error);
            m_impl->m_error = m_impl->m_transaction->error();
        }
        return DatabaseQueryResult::failed(m_impl->m_error.code,
                                           m_impl->m_error.message);
    }

    if (!m_impl->m_legacyTransaction) {
        m_impl->m_error = {};
    }
    DatabaseQueryResult result;
    result.success = true;
    result.lastInsertId = query.lastInsertId();
    const QSqlRecord record = query.record();
    for (int index = 0; index < record.count(); ++index) {
        result.columnNames.append(record.fieldName(index));
    }
    while (query.next()) {
        QVariantMap row;
        QVariantList values;
        for (int index = 0; index < record.count(); ++index) {
            row.insert(record.fieldName(index), query.value(index));
            values.append(query.value(index));
        }
        result.rowValues.append(std::move(values));
        result.rows.append(std::move(row));
    }
    m_impl->m_rowsAffected = query.numRowsAffected();
    result.rowsAffected = m_impl->m_rowsAffected;
    return result;
}

Selector Query::select(const QStringList& fields) const
{
    return Selector(this, fields);
}

Inserter Query::insert(const QStringList& fields) const
{
    return Inserter(this, fields);
}

Deleter Query::delete_(OP::Clause&& whereClause) const
{
    return Deleter(this, std::move(whereClause));
}

Updater Query::update(const QVariantMap& updateValues) const
{
    return Updater(this, updateValues);
}

bool Query::transact(std::function<void()>&& operations)
{
    m_impl->m_error = {};
    m_impl->m_legacyTransaction = true;
    if (!m_impl->m_database.transaction()) {
        m_impl->m_legacyTransaction = false;
        m_impl->m_error = {DatabaseErrorCode::Transaction,
                           m_impl->m_database.lastError().text()};
        return false;
    }

    std::move(operations)();
    const bool failed = m_impl->m_error.isError();
    const bool completed = failed ? m_impl->m_database.rollback()
                                  : m_impl->m_database.commit();
    m_impl->m_legacyTransaction = false;
    if (!completed && !m_impl->m_error.isError()) {
        m_impl->m_error = {DatabaseErrorCode::Transaction,
                           m_impl->m_database.lastError().text()};
    }
    return !failed && completed;
}

void Query::release() const
{
    if (!m_impl || !m_impl->m_database.isValid() || !m_impl->m_ownsConnection) {
        return;
    }
    const QString connectionName = m_impl->m_database.connectionName();
    m_impl->m_database = {};
    DB_CNT_POOL->release(connectionName);
    m_impl->m_ownsConnection = false;
}

bool Query::hasFeature(QSqlDriver::DriverFeature feature) const
{
    return m_impl && m_impl->m_database.driver()
        && m_impl->m_database.driver()->hasFeature(feature);
}

QSqlError Query::lastError() const { return m_impl->m_lastSqlError; }
DatabaseError Query::error() const { return m_impl->m_error; }
qint64 Query::rowsAffected() const { return m_impl->m_rowsAffected; }
bool Query::hasError() const { return m_impl->m_error.isError(); }
QString Query::tableName() const { return m_impl->m_tableName; }
QString Query::primaryKeyName() const { return m_impl->m_primaryKey; }
QStringList Query::columnNames() const { return m_impl->m_columnNames; }

QStringList Query::tableColumnNames(const QString& tableName) const
{
    QStringList result;
    const QSqlRecord columns = m_impl->m_database.record(tableName);
    for (int index = 0; index < columns.count(); ++index) {
        result.append(columns.fieldName(index));
    }
    return result;
}
