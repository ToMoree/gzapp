#include "database/sp_call/activeprojectrepository.h"

#include "database/base/query.h"
#include "database/base/transactioncontext.h"
#include "domain/patternsnapshotjson.h"
#include "domain/patternvalidator.h"

#include <QSet>

#include <utility>

namespace gz::database {
namespace {

QSet<QString> snapshotAssetKeys(const domain::PatternSnapshot& snapshot)
{
    QSet<QString> keys;
    for (const domain::ImageCard& imageCard : snapshot.imageCards) {
        keys.insert(imageCard.localAssetKey);
    }
    return keys;
}

DatabaseValueResult<domain::PatternSnapshot> readSnapshot(Query& query,
                                                          const QString& projectId)
{
    const auto result = query.execute({QStringLiteral(
        "SELECT pattern_snapshot_json FROM active_project WHERE id = ?"), {projectId}});
    if (!result.success) {
        return DatabaseValueResult<domain::PatternSnapshot>::failed(result.error.code,
                                                                    result.error.message);
    }
    if (result.rows.isEmpty()) {
        return DatabaseValueResult<domain::PatternSnapshot>::failed(
            DatabaseErrorCode::NotFound, QStringLiteral("Active Project 不存在"));
    }

    domain::SnapshotJsonResult snapshotResult = domain::PatternSnapshotJson::deserialize(
        result.rows.first().value(QStringLiteral("pattern_snapshot_json")).toString());
    if (!snapshotResult.isSuccess()) {
        return DatabaseValueResult<domain::PatternSnapshot>::failed(
            DatabaseErrorCode::InvalidData,
            QStringLiteral("Project 快照无效：%1").arg(snapshotResult.detail));
    }
    return DatabaseValueResult<domain::PatternSnapshot>::succeeded(
        std::move(*snapshotResult.snapshot));
}

DatabaseWriteResult failedFrom(const DatabaseQueryResult& result)
{
    return DatabaseWriteResult::failed(result.error.code, result.error.message);
}

} // namespace

DatabaseWriteResult ActiveProjectRepository::create(const domain::ActiveProject& project) const
{
    const domain::ValidationResult snapshotValidation =
        domain::PatternValidator::validateSnapshot(project.patternSnapshot());
    const domain::ValidationResult progressValidation =
        domain::PatternValidator::validateProgress(project.patternSnapshot(), project.progress());
    if (!snapshotValidation.isValid() || !progressValidation.isValid()
        || project.id().trimmed().isEmpty() || project.sourcePatternId().trimmed().isEmpty()
        || project.sourcePatternId() != project.patternSnapshot().patternId
        || project.createdAt() < 0 || project.updatedAt() < project.createdAt()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("Active Project 字段无效"));
    }

    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query projectQuery(transaction, QStringLiteral("active_project"), QStringLiteral("id"));
    const auto inserted = projectQuery.execute({QStringLiteral(
        "INSERT INTO active_project("
        "singleton_key, id, source_pattern_id, pattern_snapshot_json, "
        "current_round_index, current_step_index, current_repeat, created_at, updated_at) "
        "VALUES(1, ?, ?, ?, ?, ?, ?, ?, ?)"),
        {project.id(),
         project.sourcePatternId(),
         domain::PatternSnapshotJson::serialize(project.patternSnapshot()),
         project.progress().roundIndex,
         project.progress().stepIndex,
         project.progress().currentRepeat,
         project.createdAt(),
         project.updatedAt()}});
    if (!inserted.success) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                           inserted.error.message);
    }

    Query assetQuery(transaction, QStringLiteral("active_project_asset_refs"));
    for (const QString& assetKey : snapshotAssetKeys(project.patternSnapshot())) {
        const auto assetInserted = assetQuery.execute({QStringLiteral(
            "INSERT INTO active_project_asset_refs(active_project_id, asset_key) VALUES(?, ?)"),
            {project.id(), assetKey}});
        if (!assetInserted.success) {
            return failedFrom(assetInserted);
        }
    }

    const auto committed = transaction.commit();
    return committed.success
        ? DatabaseWriteResult::succeeded(inserted.rowsAffected)
        : committed;
}

DatabaseValueResult<domain::ActiveProject> ActiveProjectRepository::load() const
{
    Query query(QStringLiteral("active_project"), QStringLiteral("id"));
    const auto result = query.execute({QStringLiteral(
        "SELECT id, source_pattern_id, pattern_snapshot_json, current_round_index, "
        "current_step_index, current_repeat, created_at, updated_at "
        "FROM active_project WHERE singleton_key = 1"), {}});
    if (!result.success) {
        return DatabaseValueResult<domain::ActiveProject>::failed(result.error.code,
                                                                  result.error.message);
    }
    if (result.rows.isEmpty()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::NotFound, QStringLiteral("Active Project 不存在"));
    }

    const QVariantMap& row = result.rows.first();
    const QString projectId = row.value(QStringLiteral("id")).toString();
    const QString sourcePatternId = row.value(QStringLiteral("source_pattern_id")).toString();
    domain::SnapshotJsonResult snapshotResult = domain::PatternSnapshotJson::deserialize(
        row.value(QStringLiteral("pattern_snapshot_json")).toString());
    if (!snapshotResult.isSuccess()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::InvalidData,
            QStringLiteral("Project 快照无效：%1").arg(snapshotResult.detail));
    }
    if (sourcePatternId != snapshotResult.snapshot->patternId) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::InvalidData,
            QStringLiteral("Project 来源 Pattern 与快照不一致"));
    }

    const domain::ProjectProgress progress{
        row.value(QStringLiteral("current_round_index")).toInt(),
        row.value(QStringLiteral("current_step_index")).toInt(),
        row.value(QStringLiteral("current_repeat")).toInt(),
    };
    const domain::ValidationResult validation =
        domain::PatternValidator::validateProgress(*snapshotResult.snapshot, progress);
    if (!validation.isValid()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::InvalidData, validation.issues().first().path);
    }

    const auto assets = query.execute({QStringLiteral(
        "SELECT asset_key FROM active_project_asset_refs WHERE active_project_id = ?"),
        {projectId}});
    if (!assets.success) {
        return DatabaseValueResult<domain::ActiveProject>::failed(assets.error.code,
                                                                  assets.error.message);
    }
    QSet<QString> storedAssetKeys;
    for (const QVariantMap& assetRow : assets.rows) {
        storedAssetKeys.insert(assetRow.value(QStringLiteral("asset_key")).toString());
    }
    if (storedAssetKeys != snapshotAssetKeys(*snapshotResult.snapshot)) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::InvalidData,
            QStringLiteral("Project 图片资源引用与快照不一致"));
    }

    domain::ActiveProject project(projectId,
                                  sourcePatternId,
                                  std::move(*snapshotResult.snapshot),
                                  progress,
                                  row.value(QStringLiteral("created_at")).toLongLong(),
                                  row.value(QStringLiteral("updated_at")).toLongLong());
    return DatabaseValueResult<domain::ActiveProject>::succeeded(std::move(project));
}

DatabaseWriteResult ActiveProjectRepository::updateProgress(
    const QString& projectId, const domain::ProjectProgress& progress, qint64 updatedAt) const
{
    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query query(transaction, QStringLiteral("active_project"), QStringLiteral("id"));
    auto snapshotResult = readSnapshot(query, projectId);
    if (!snapshotResult.isSuccess()) {
        transaction.rollback();
        return DatabaseWriteResult::failed(snapshotResult.error.code,
                                           snapshotResult.error.message);
    }
    const domain::ValidationResult validation =
        domain::PatternValidator::validateProgress(*snapshotResult.value, progress);
    if (!validation.isValid()) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           validation.issues().first().path);
    }

    const auto updated = query.execute({QStringLiteral(
        "UPDATE active_project SET current_round_index = ?, current_step_index = ?, "
        "current_repeat = ?, updated_at = ? WHERE id = ? AND updated_at <= ?"),
        {progress.roundIndex, progress.stepIndex, progress.currentRepeat,
         updatedAt, projectId, updatedAt}});
    if (!updated.success) {
        return failedFrom(updated);
    }
    if (updated.rowsAffected != 1) {
        transaction.rollback();
        return DatabaseWriteResult::failed(
            DatabaseErrorCode::Conflict,
            QStringLiteral("Project 不存在或更新时间倒退"));
    }

    const auto committed = transaction.commit();
    return committed.success
        ? DatabaseWriteResult::succeeded(updated.rowsAffected)
        : committed;
}

DatabaseWriteResult ActiveProjectRepository::remove(const QString& projectId) const
{
    Query query(QStringLiteral("active_project"), QStringLiteral("id"));
    const auto result = query.execute(
        {QStringLiteral("DELETE FROM active_project WHERE id = ?"), {projectId}});
    if (!result.success) {
        return failedFrom(result);
    }
    if (result.rowsAffected != 1) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Active Project 不存在"));
    }
    return DatabaseWriteResult::succeeded(result.rowsAffected);
}

} // namespace gz::database
