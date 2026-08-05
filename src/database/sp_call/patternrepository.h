#pragma once

#include "database/base/databaseresult.h"
#include "domain/pattern.h"

#include <QList>
#include <QString>

namespace gz::database {

class PatternRepository
{
public:
    [[nodiscard]] DatabaseWriteResult save(const domain::Pattern &pattern) const;
    [[nodiscard]] DatabaseValueResult<domain::Pattern> load(const QString &patternId) const;
    [[nodiscard]] DatabaseValueResult<QList<domain::Pattern>> loadAll() const;
    [[nodiscard]] DatabaseWriteResult remove(const QString &patternId) const;
};

} // namespace gz::database
