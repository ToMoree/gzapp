#pragma once

#include "database/base/databaseresult.h"
#include "domain/pattern.h"
#include "domain/validationresult.h"

#include <functional>

namespace gz::database {

class PatternRepository;

} // namespace gz::database

namespace gz::application {

class PatternService
{
public:
    using Clock = std::function<qint64()>;
    using IdGenerator = std::function<QString()>;

    explicit PatternService(database::PatternRepository& repository,
                            Clock clock = {},
                            IdGenerator idGenerator = {});

    [[nodiscard]] database::DatabaseValueResult<domain::Pattern> save(
        domain::Pattern pattern) const;
    [[nodiscard]] database::DatabaseValueResult<domain::Pattern> load(
        const QString& patternId) const;
    [[nodiscard]] database::DatabaseValueResult<QList<domain::Pattern>> loadAll() const;
    [[nodiscard]] database::DatabaseWriteResult remove(const QString& patternId) const;
    [[nodiscard]] domain::ValidationResult validateForSave(
        const domain::Pattern &pattern) const;
    [[nodiscard]] domain::ValidationResult validateForProject(
        const domain::Pattern &pattern) const;

private:
    database::PatternRepository& m_repository;
    Clock m_clock;
    IdGenerator m_idGenerator;
};

} // namespace gz::application
