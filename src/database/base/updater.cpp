#include "updater.h"
#include "query.h"

struct Updater::UpdaterPrivate
{
    UpdaterPrivate(const Query* q, const QVariantMap& updateValues)
        : m_query(q)
        , m_updateValues(updateValues)
    {}

    const Query*        m_query;
    const QVariantMap   m_updateValues;

    gz::database::SqlStatement m_where;
};

const QString Updater::UPDATE_SQL { "UPDATE %1 SET %2 WHERE %3" };

/***************************************************************************************/

Updater::Updater(const Query* q, const QVariantMap& updateValues)
    : impl(new UpdaterPrivate(q, updateValues))
{ }

Updater::~Updater()
{ }

Updater::Updater(Updater &&) = default;

Updater Updater::where(OP::Clause&& clause) &&
{
    impl->m_where = std::move(clause).statement();
    return std::move(*this);
}
bool Updater::perform() &&
{
    QStringList setPart;
    QVariantList bindings;
    for(const QString& key : impl->m_updateValues.keys())
    {
        setPart << QString("\"%1\"=?").arg(key);
        bindings.append(impl->m_updateValues.value(key));
    }

    const QString sql = Updater::UPDATE_SQL
                    .arg(impl->m_query->tableName())
                    .arg(setPart.join(','))
                    .arg(impl->m_where.sql.isEmpty() ? "True" : impl->m_where.sql);

    bindings.append(impl->m_where.bindings);
    const auto result = impl->m_query->execute({sql, bindings});
    return result.success && result.rowsAffected > 0;
}
