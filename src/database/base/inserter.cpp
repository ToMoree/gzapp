#include "inserter.h"
#include "query.h"
#include <utility>

struct Inserter::InserterPrivate
{
    InserterPrivate(const Query* q, const QStringList& fields)
        : m_query(q)
        , m_fields(fields)
    {}

    const Query*        m_query;
    const QStringList   m_fields;

    QList<QVariantList> m_data;
};

/***************************************************************************************/

const QString Inserter::INSERT_SQL { "INSERT INTO %1 %2 VALUES %3 RETURNING %4;" };

Inserter::Inserter(const Query* q, const QStringList& fields)
    : impl(new InserterPrivate(q, fields))
{ }

Inserter::~Inserter()
{ }

Inserter::Inserter(Inserter &&) = default;

InserterPerformer Inserter::values(const QVariantList& data) &&
{
    return InserterPerformer(std::move(*this)).values(data);
}

/***************************************************************************************/

InserterPerformer::~InserterPerformer()
{ }

InserterPerformer::InserterPerformer(Inserter&& inserter)
    : impl(std::move(inserter.impl))
{ }

InserterPerformer InserterPerformer::values(const QVariantList& data) &&
{
    impl->m_data.append(data);
    return std::move(*this);
}

QList<QVariant> InserterPerformer::perform() &&
{
    QList<QVariant> result;

    QStringList valueTail;
    QVariantList bindings;
    for(const QVariantList& dataTuple : std::as_const(impl->m_data))
    {
        if (dataTuple.size() != impl->m_fields.size()) {
            return result;
        }
        valueTail << QString("(%1)")
                         .arg(QStringList(dataTuple.size(), QStringLiteral("?")).join(','));
        bindings.append(dataTuple);
    }

    const QString sql = Inserter::INSERT_SQL
                    .arg(impl->m_query->tableName(),
                         QString("(%1)").arg(impl->m_fields.join(',')),
                         valueTail.join(','),
                         impl->m_query->primaryKeyName());

    const auto execution = impl->m_query->execute({sql, bindings});
    for (const QVariantList& row : execution.rowValues) {
        if (!row.isEmpty()) {
            result.append(row.first());
        }
    }

    return result;
}
