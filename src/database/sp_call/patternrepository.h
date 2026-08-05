#pragma once

#include "database/base/databaseresult.h"
#include "domain/pattern.h"

#include <QList>
#include <QString>

namespace gz::database {

class PatternRepository
{
public:
    virtual ~PatternRepository() = default;
    [[nodiscard]] virtual DatabaseWriteResult save(const domain::Pattern &pattern) const;
    [[nodiscard]] virtual DatabaseValueResult<domain::Pattern> load(
        const QString &patternId) const;
    [[nodiscard]] virtual DatabaseValueResult<QList<domain::Pattern>> loadAll() const;
    [[nodiscard]] virtual DatabaseWriteResult remove(const QString &patternId) const;
};

} // namespace gz::database
