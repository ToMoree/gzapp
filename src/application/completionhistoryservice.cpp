#include "application/completionhistoryservice.h"

#include "database/sp_call/completionsummaryrepository.h"

namespace gz::application {

CompletionHistoryService::CompletionHistoryService(
    database::CompletionSummaryRepository &repository)
    : m_repository(repository)
{
}

database::DatabaseValueResult<QList<domain::CompletionSummary>>
CompletionHistoryService::load(const QString &patternId) const
{
    if (patternId.trimmed().isEmpty()) {
        return database::DatabaseValueResult<QList<domain::CompletionSummary>>::failed(
            database::DatabaseErrorCode::InvalidData, QStringLiteral("Pattern 标识为空"));
    }
    return m_repository.loadForPattern(patternId);
}

} // namespace gz::application
