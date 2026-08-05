#pragma once

#include <QString>
#include <QVariant>

#include <optional>
#include <utility>

namespace gz::database {

enum class DatabaseErrorCode
{
    None,
    Connection,
    Query,
    Transaction,
    NotFound,
    Conflict,
    InvalidData,
    UnsupportedSchemaVersion,
    MigrationResource,
};

struct DatabaseError
{
    DatabaseErrorCode code = DatabaseErrorCode::None;
    QString message;

    [[nodiscard]] bool isError() const noexcept
    {
        return code != DatabaseErrorCode::None;
    }
};

struct DatabaseWriteResult
{
    bool success = false;
    qint64 rowsAffected = 0;
    DatabaseError error;

    [[nodiscard]] static DatabaseWriteResult succeeded(qint64 rowsAffected = 0)
    {
        return {true, rowsAffected, {}};
    }

    [[nodiscard]] static DatabaseWriteResult failed(DatabaseErrorCode code, QString message)
    {
        return {false, 0, {code, std::move(message)}};
    }
};

struct DatabaseQueryResult
{
    bool success = false;
    qint64 rowsAffected = 0;
    QVariant lastInsertId;
    QStringList columnNames;
    QList<QVariantList> rowValues;
    QList<QVariantMap> rows;
    DatabaseError error;

    [[nodiscard]] static DatabaseQueryResult failed(DatabaseErrorCode code, QString message)
    {
        return {false, 0, {}, {}, {}, {}, {code, std::move(message)}};
    }
};

struct DatabaseInsertResult
{
    bool success = false;
    qint64 rowsAffected = 0;
    QList<QVariant> primaryKeys;
    DatabaseError error;

    [[nodiscard]] static DatabaseInsertResult failed(DatabaseErrorCode code, QString message)
    {
        return {false, 0, {}, {code, std::move(message)}};
    }
};

template<typename T>
struct DatabaseValueResult
{
    std::optional<T> value;
    DatabaseError error;

    [[nodiscard]] bool isSuccess() const noexcept
    {
        return value.has_value() && !error.isError();
    }

    [[nodiscard]] static DatabaseValueResult succeeded(T result)
    {
        return {std::move(result), {}};
    }

    [[nodiscard]] static DatabaseValueResult failed(DatabaseErrorCode code, QString message)
    {
        return {std::nullopt, {code, std::move(message)}};
    }
};

} // namespace gz::database
