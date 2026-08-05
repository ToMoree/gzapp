#include "deleter.h"
#include "query.h"

struct Deleter::DeleterPrivate
{
    DeleterPrivate(const Query *q, OP::Clause&& whereClause)
        : m_query(q)
        , m_where{std::move(whereClause).statement()}
    {}

    const Query*        m_query;
    gz::database::SqlStatement m_where;
};

const QString Deleter::DELETE_SQL { "DELETE FROM %1 WHERE %2;" };

/***************************************************************************************/

Deleter::Deleter(const Query *q, OP::Clause&& whereClause)
    : impl(new DeleterPrivate(q, std::forward<OP::Clause>(whereClause)))
{ }

Deleter::~Deleter()
{ }

Deleter::Deleter(Deleter &&) = default;

bool Deleter::perform() &&
{
    const QString sql = Deleter::DELETE_SQL
                    .arg(impl->m_query->tableName())
                    .arg(impl->m_where.sql.isEmpty() ? "True" : impl->m_where.sql);

    const auto result = impl->m_query->execute({sql, impl->m_where.bindings});
    return result.success && result.rowsAffected > 0;
}
