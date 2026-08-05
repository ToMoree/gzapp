#pragma once

#include "databaseresult.h"
#include "dbconnectionpool.h"
#include "sqlstatement.h"
#include "where.h"

#include <QSqlDriver>
#include <QStringList>

#include <functional>
#include <memory>

QT_FORWARD_DECLARE_CLASS(Selector)
QT_FORWARD_DECLARE_CLASS(Inserter)
QT_FORWARD_DECLARE_CLASS(Deleter)
QT_FORWARD_DECLARE_CLASS(Updater)
QT_FORWARD_DECLARE_CLASS(QSqlError)

namespace gz::database {
class TransactionContext;
}

class Query
{
    Q_DISABLE_COPY(Query)
public:
    Query(const QString& tableName = {}, const QString& primaryKey = {});
    Query(gz::database::TransactionContext& transaction,
          const QString& tableName = {}, const QString& primaryKey = {});
    ~Query();

    Query(Query&&) noexcept;
    Query& operator=(Query&& other) noexcept;

    static void setQueryLoggingEnabled(bool enabled);

    Selector select(const QStringList& fields = {}) const;
    Inserter insert(const QStringList& fields) const;
    Deleter delete_(OP::Clause&& whereClause) const;
    Updater update(const QVariantMap& updateValues) const;

    [[nodiscard]] gz::database::DatabaseQueryResult execute(
        const gz::database::SqlStatement& statement) const;

    // Kept for source compatibility. Prefer TransactionContext for new code.
    bool transact(std::function<void()>&& operations);
    void release() const;

    [[nodiscard]] bool hasFeature(QSqlDriver::DriverFeature feature) const;
    [[nodiscard]] QSqlError lastError() const;
    [[nodiscard]] gz::database::DatabaseError error() const;
    [[nodiscard]] qint64 rowsAffected() const;
    [[nodiscard]] bool hasError() const;
    [[nodiscard]] QString tableName() const;
    [[nodiscard]] QString primaryKeyName() const;
    [[nodiscard]] QStringList columnNames() const;
    [[nodiscard]] QStringList tableColumnNames(const QString& tableName) const;

private:
    static bool LOG_QUERIES;
    struct QueryPrivate;
    std::unique_ptr<QueryPrivate> m_impl;
};
