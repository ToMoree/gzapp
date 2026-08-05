#pragma once

#include <QString>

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
    DatabaseError error;

    [[nodiscard]] static DatabaseWriteResult succeeded()
    {
        return {true, {}};
    }

    [[nodiscard]] static DatabaseWriteResult failed(DatabaseErrorCode code, QString message)
    {
        return {false, {code, std::move(message)}};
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
