#include "where.h"

namespace OP
{

Clause Clause::operator!() &&
{
    m_statement.sql = QStringLiteral("NOT (%1)").arg(m_statement.sql);
    return std::move(*this);
}

Clause Clause::operator&&(Clause&& other) &&
{
    m_statement.sql = QStringLiteral("(%1) AND (%2)")
                          .arg(m_statement.sql, other.m_statement.sql);
    m_statement.bindings.append(other.m_statement.bindings);
    return std::move(*this);
}

Clause Clause::operator||(Clause&& other) &&
{
    m_statement.sql = QStringLiteral("(%1) OR (%2)")
                          .arg(m_statement.sql, other.m_statement.sql);
    m_statement.bindings.append(other.m_statement.bindings);
    return std::move(*this);
}

gz::database::SqlStatement Clause::statement() &&
{
    return std::move(m_statement);
}

Clause EQ(const QString& fieldName, const QVariant& value)
{
    if (!value.isValid() || value.isNull()) {
        return IS_NULL(fieldName);
    }
    return Clause{fieldName, QStringLiteral("="), QStringLiteral("?"), {value}};
}

Clause NEQ(const QString& fieldName, const QVariant& value)
{
    if (!value.isValid() || value.isNull()) {
        return Clause{fieldName, QStringLiteral("IS NOT"), QStringLiteral("NULL")};
    }
    return Clause{fieldName, QStringLiteral("!="), QStringLiteral("?"), {value}};
}

Clause LT(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral("<"), QStringLiteral("?"), {value}};
}

Clause GT(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral(">"), QStringLiteral("?"), {value}};
}

Clause LE(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral("<="), QStringLiteral("?"), {value}};
}

Clause GE(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral(">="), QStringLiteral("?"), {value}};
}

Clause IN(const QString& fieldName, const QVariantList& values)
{
    if (values.isEmpty()) {
        return Clause{QStringLiteral("1"), QStringLiteral("="), QStringLiteral("0")};
    }
    QStringList placeholders(values.size(), QStringLiteral("?"));
    return Clause{fieldName, QStringLiteral("IN"),
                  QStringLiteral("(%1)").arg(placeholders.join(',')), values};
}

Clause IS_NULL(const QString& fieldName)
{
    return Clause{fieldName, QStringLiteral("IS"), QStringLiteral("NULL")};
}

} // namespace OP
