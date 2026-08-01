#include "query.h"

#include "selector.h"
#include "inserter.h"
#include "deleter.h"
#include "updater.h"

#include <QSqlDatabase>
#include <QSqlRecord>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlIndex>
#include <QUuid>

#include <QDebug>

#include <stdexcept>
#include <utility>

struct Query::QueryPrivate
{
    QueryPrivate(const QString& tableName, const QString& pkey)
        : m_DB(DB_CNT_POOL->getSqlDatabase())
        , m_tableName(tableName)
    {
        if (!m_DB.isOpen()){
            if (!m_DB.open())
                throw std::runtime_error("Database was not opened! =(");
        }

        m_pkey = pkey.isEmpty() ? m_DB.primaryIndex(m_tableName).fieldName(0) : pkey;

        QSqlRecord columns = m_DB.record(m_tableName);
        for(int i = 0; i < columns.count(); ++i)
            m_columnNames << columns.fieldName(i);
    }

    QSqlDatabase    m_DB{};
    QString         m_tableName{};
    QString         m_pkey{};
    QStringList     m_columnNames{};
    QSqlError       m_lastError{};
};

bool Query::LOG_QUERIES { false };

/**********************************************************************************/

Query::Query(const QString& tableName, const QString& pkey)
    : m_impl(new QueryPrivate(tableName, pkey))
{ }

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
    Query::LOG_QUERIES = enabled;
}

QSqlQuery Query::performSQL(const QString& sql) const
{
    QSqlQuery sqlQuery(m_impl->m_DB);
    sqlQuery.exec(sql);

    if (Query::LOG_QUERIES)
        qDebug() << sqlQuery.lastQuery();

    m_impl->m_lastError = sqlQuery.lastError();
    return sqlQuery;
}

QSqlError Query::lastError() const
{
    return m_impl->m_lastError;
}

bool Query::hasError() const
{
    return m_impl->m_lastError.isValid();
}

QString Query::tableName() const
{
    return m_impl->m_tableName;
}

QString Query::primaryKeyName() const
{
    return m_impl->m_pkey;
}

QStringList Query::columnNames() const
{
    return m_impl->m_columnNames;
}

QStringList Query::tableColumnNames(const QString& tableName) const
{
    QStringList result;

    QSqlRecord columns = m_impl->m_DB.record(tableName);
    for(int i=0; i < columns.count(); ++i)
        result << columns.fieldName(i);

    return result;
}

Selector Query::select(const QStringList& fields) const
{
    if(tableName().isEmpty()){
        qDebug()<<"ERROR:" << "select with empty table name.";
    }
    return Selector(this, fields);
}

Inserter Query::insert(const QStringList& fields) const
{
    if(tableName().isEmpty()){
        qDebug()<<"ERROR:" << "insert with empty table name.";
    }
    return Inserter(this, fields);
}

Deleter Query::delete_(OP::Clause&& whereClause) const
{
    if(tableName().isEmpty()){
        qDebug()<<"ERROR:" << "delete_ with empty table name.";
    }
    return Deleter(this, std::forward<OP::Clause>(whereClause));
}

Updater Query::update(const QVariantMap& updateValues) const
{
    if(tableName().isEmpty()){
        qDebug()<<"ERROR:" << "update with empty table name.";
    }
    return Updater(this, updateValues);
}

bool Query::transact(std::function<void ()>&& operations)
{
    bool result;

    if (m_impl->m_DB.transaction()){
        std::move(operations)();

        if (hasError()){
            m_impl->m_DB.rollback();
            result = false;
        }
        else
            result = m_impl->m_DB.commit();
    }
    else
        return false;

    return result;
}

void Query::release() const
{
    if (!m_impl || !m_impl->m_DB.isValid()) {
        return;
    }

    const QString connectionName = m_impl->m_DB.connectionName();
    m_impl->m_DB = QSqlDatabase();
    DB_CNT_POOL->release(connectionName);
}

bool Query::hasFeature(QSqlDriver::DriverFeature feature) const
{
    return m_impl && m_impl->m_DB.driver()
        && m_impl->m_DB.driver()->hasFeature(feature);
}
