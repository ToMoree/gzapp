#pragma once

#include "database/base/databaseresult.h"
#include "domain/completionsummary.h"

#include <QList>
#include <QString>

namespace gz::database {

class CompletionSummaryRepository
{
public:
    virtual ~CompletionSummaryRepository() = default;

    [[nodiscard]] virtual DatabaseWriteResult completeProject(
        const QString &projectId,
        const domain::CompletionSummary &summary) const;
    [[nodiscard]] virtual DatabaseValueResult<QList<domain::CompletionSummary>> loadForPattern(
        const QString &patternId) const;
};

} // namespace gz::database
