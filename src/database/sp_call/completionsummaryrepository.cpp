#include "database/sp_call/completionsummaryrepository.h"

#include "database/base/query.h"
#include "database/base/transactioncontext.h"

namespace gz::database {

DatabaseWriteResult CompletionSummaryRepository::completeProject(
    const QString &projectId,
    const domain::CompletionSummary &summary) const
{
    if (projectId.trimmed().isEmpty() || summary.id.trimmed().isEmpty()
        || summary.patternId.trimmed().isEmpty() || summary.completedAt < 0
        || summary.totalElapsedMs < 0) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("完成摘要字段无效"));
    }

    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query query(transaction, QStringLiteral("completion_summaries"), QStringLiteral("id"));
    const auto project = query.execute({QStringLiteral(
        "SELECT source_pattern_id FROM projects WHERE id = ?"), {projectId}});
    if (!project.success) {
        return DatabaseWriteResult::failed(project.error.code, project.error.message);
    }
    if (project.rows.size() != 1) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Project 不存在"));
    }
    if (project.rows.first().value(QStringLiteral("source_pattern_id")).toString()
        != summary.patternId) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("完成摘要与 Project 来源不一致"));
    }

    const auto inserted = query.execute({QStringLiteral(
        "INSERT INTO completion_summaries(id, pattern_id, completed_at, total_elapsed_ms) "
        "VALUES(?, ?, ?, ?)"),
        {summary.id, summary.patternId, summary.completedAt, summary.totalElapsedMs}});
    if (!inserted.success) {
        return DatabaseWriteResult::failed(inserted.error.code, inserted.error.message);
    }
    const auto removed = query.execute({QStringLiteral(
        "DELETE FROM projects WHERE id = ?"), {projectId}});
    if (!removed.success) {
        return DatabaseWriteResult::failed(removed.error.code, removed.error.message);
    }
    if (removed.rowsAffected != 1) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                           QStringLiteral("Project 完成事务冲突"));
    }
    const auto committed = transaction.commit();
    return committed.success ? DatabaseWriteResult::succeeded(1) : committed;
}

DatabaseValueResult<QList<domain::CompletionSummary>>
CompletionSummaryRepository::loadForPattern(const QString &patternId) const
{
    Query query(QStringLiteral("completion_summaries"), QStringLiteral("id"));
    const auto result = query.execute({QStringLiteral(
        "SELECT id, pattern_id, completed_at, total_elapsed_ms "
        "FROM completion_summaries WHERE pattern_id = ? "
        "ORDER BY completed_at DESC"), {patternId}});
    if (!result.success) {
        return DatabaseValueResult<QList<domain::CompletionSummary>>::failed(
            result.error.code, result.error.message);
    }
    QList<domain::CompletionSummary> summaries;
    summaries.reserve(result.rows.size());
    for (const QVariantMap &row : result.rows) {
        summaries.append({row.value(QStringLiteral("id")).toString(),
                          row.value(QStringLiteral("pattern_id")).toString(),
                          row.value(QStringLiteral("completed_at")).toLongLong(),
                          row.value(QStringLiteral("total_elapsed_ms")).toLongLong()});
    }
    return DatabaseValueResult<QList<domain::CompletionSummary>>::succeeded(
        std::move(summaries));
}

} // namespace gz::database
