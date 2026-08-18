#pragma once

#include "database/base/databaseresult.h"
#include "domain/completionsummary.h"

#include <QList>
#include <QString>

namespace gz::database { class CompletionSummaryRepository; }

namespace gz::application {

class CompletionHistoryService
{
public:
    explicit CompletionHistoryService(database::CompletionSummaryRepository &repository);
    [[nodiscard]] database::DatabaseValueResult<QList<domain::CompletionSummary>> load(
        const QString &patternId) const;

private:
    database::CompletionSummaryRepository &m_repository;
};

} // namespace gz::application
