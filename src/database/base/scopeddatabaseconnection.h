#pragma once

#include <QSqlDatabase>
#include <QString>

namespace gz::database {

class ScopedDatabaseConnection final
{
public:
    ScopedDatabaseConnection();
    ~ScopedDatabaseConnection();

    ScopedDatabaseConnection(const ScopedDatabaseConnection &) = delete;
    ScopedDatabaseConnection &operator=(const ScopedDatabaseConnection &) = delete;
    ScopedDatabaseConnection(ScopedDatabaseConnection &&) = delete;
    ScopedDatabaseConnection &operator=(ScopedDatabaseConnection &&) = delete;

    [[nodiscard]] bool isOpen() const noexcept;
    [[nodiscard]] QString errorText() const;
    [[nodiscard]] QSqlDatabase &database() noexcept;

private:
    QSqlDatabase m_database;
};

} // namespace gz::database
