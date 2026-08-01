#include "where.h"

#include <QDateTime>
#include <QLocale>
#include <QMetaType>

namespace OP
{

Clause Clause::operator!() &&
{
    m_sql = QStringLiteral("NOT (%1)").arg(m_sql);
    return std::move(*this);
}

Clause Clause::operator&&(Clause&& other) &&
{
    m_sql = QStringLiteral("(%1) AND (%2)").arg(m_sql, other.m_sql);
    return std::move(*this);
}

Clause Clause::operator||(Clause&& other) &&
{
    m_sql = QStringLiteral("(%1) OR (%2)").arg(m_sql, other.m_sql);
    return std::move(*this);
}

QString Clause::getSQl() &&
{
    return std::move(m_sql);
}

QString Clause::escapeValue(const QVariant& value)
{
    if (!value.isValid() || value.isNull()) {
        return QStringLiteral("NULL");
    }

    switch (value.typeId()) {
    case QMetaType::Bool:
        return value.toBool() ? QStringLiteral("1") : QStringLiteral("0");
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return value.toString();
    case QMetaType::Float:
    case QMetaType::Double:
        return QLocale::c().toString(value.toDouble(), 'g', 17);
    case QMetaType::QByteArray:
        return QStringLiteral("X'%1'")
            .arg(QString::fromLatin1(value.toByteArray().toHex()));
    case QMetaType::QDate:
        if (!value.toDate().isValid()) {
            return QStringLiteral("NULL");
        }
        break;
    case QMetaType::QTime:
        if (!value.toTime().isValid()) {
            return QStringLiteral("NULL");
        }
        break;
    case QMetaType::QDateTime:
        if (!value.toDateTime().isValid()) {
            return QStringLiteral("NULL");
        }
        break;
    default:
        break;
    }

    QString text;
    if (value.typeId() == QMetaType::QDate) {
        text = value.toDate().toString(Qt::ISODate);
    } else if (value.typeId() == QMetaType::QTime) {
        text = value.toTime().toString(Qt::ISODate);
    } else if (value.typeId() == QMetaType::QDateTime) {
        text = value.toDateTime().toString(Qt::ISODateWithMs);
    } else {
        text = value.toString();
    }
    text.replace('\'', QStringLiteral("''"));
    return QStringLiteral("'%1'").arg(text);
}

Clause EQ(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral("="), Clause::escapeValue(value)};
}

Clause NEQ(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral("!="), Clause::escapeValue(value)};
}

Clause LT(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral("<"), Clause::escapeValue(value)};
}

Clause GT(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral(">"), Clause::escapeValue(value)};
}

Clause LE(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral("<="), Clause::escapeValue(value)};
}

Clause GE(const QString& fieldName, const QVariant& value)
{
    return Clause{fieldName, QStringLiteral(">="), Clause::escapeValue(value)};
}

Clause IN(const QString& fieldName, const QVariantList& values)
{
    QStringList escapedValues;
    escapedValues.reserve(values.size());
    for (const QVariant& value : values) {
        escapedValues.append(Clause::escapeValue(value));
    }
    return Clause{fieldName, QStringLiteral("IN"),
                  QStringLiteral("(%1)").arg(escapedValues.join(','))};
}

Clause IS_NULL(const QString& fieldName)
{
    return Clause{fieldName, QStringLiteral("IS"), QStringLiteral("NULL")};
}

} // namespace OP
