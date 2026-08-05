#include "database/sp_call/activeprojectrepository.h"

#include "database/base/scopeddatabaseconnection.h"
#include "domain/patternsnapshotjson.h"
#include "domain/patternvalidator.h"

#include <QSet>
#include <QSqlError>
#include <QSqlQuery>

#include <utility>

namespace gz::database {
namespace {

DatabaseWriteResult rollbackQueryFailure(QSqlDatabase &database, const QSqlQuery &query)
{
    database.rollback();
    return DatabaseWriteResult::failed(DatabaseErrorCode::Query, query.lastError().text());
}

QSet<QString> snapshotAssetKeys(const domain::PatternSnapshot &snapshot)
{
    QSet<QString> keys;
    for (const domain::ImageCard &imageCard : snapshot.imageCards)
        keys.insert(imageCard.localAssetKey);
    return keys;
}

DatabaseValueResult<domain::PatternSnapshot> readSnapshot(QSqlDatabase &database,
                                                          const QString &projectId)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
            "SELECT pattern_snapshot_json FROM active_project WHERE id = ?"));
    query.addBindValue(projectId);
    if (!query.exec()) {
        return DatabaseValueResult<domain::PatternSnapshot>::failed(DatabaseErrorCode::Query,
                                                                    query.lastError().text());
    }
    if (!query.next()) {
        return DatabaseValueResult<domain::PatternSnapshot>::failed(
                DatabaseErrorCode::NotFound, QStringLiteral("Active Project 不存在"));
    }

    domain::SnapshotJsonResult snapshotResult =
            domain::PatternSnapshotJson::deserialize(query.value(0).toString());
    if (!snapshotResult.isSuccess()) {
        return DatabaseValueResult<domain::PatternSnapshot>::failed(
                DatabaseErrorCode::InvalidData,
                QStringLiteral("Project 快照无效：%1").arg(snapshotResult.detail));
    }
    return DatabaseValueResult<domain::PatternSnapshot>::succeeded(
            std::move(*snapshotResult.snapshot));
}

} // namespace

DatabaseWriteResult ActiveProjectRepository::create(const domain::ActiveProject &project) const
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

    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }
    QSqlDatabase &database = connection.database();
    if (!database.transaction()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           database.lastError().text());
    }

    QSqlQuery projectQuery(database);
    projectQuery.prepare(QStringLiteral(
            "INSERT INTO active_project("
            "singleton_key, id, source_pattern_id, pattern_snapshot_json, "
            "current_round_index, current_step_index, current_repeat, created_at, updated_at) "
            "VALUES(1, ?, ?, ?, ?, ?, ?, ?, ?)"));
    projectQuery.addBindValue(project.id());
    projectQuery.addBindValue(project.sourcePatternId());
    projectQuery.addBindValue(domain::PatternSnapshotJson::serialize(project.patternSnapshot()));
    projectQuery.addBindValue(project.progress().roundIndex);
    projectQuery.addBindValue(project.progress().stepIndex);
    projectQuery.addBindValue(project.progress().currentRepeat);
    projectQuery.addBindValue(project.createdAt());
    projectQuery.addBindValue(project.updatedAt());
    if (!projectQuery.exec()) {
        database.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                           projectQuery.lastError().text());
    }

    const QSet<QString> assetKeys = snapshotAssetKeys(project.patternSnapshot());
    for (const QString &assetKey : assetKeys) {
        QSqlQuery assetQuery(database);
        assetQuery.prepare(QStringLiteral(
                "INSERT INTO active_project_asset_refs(active_project_id, asset_key) "
                "VALUES(?, ?)"));
        assetQuery.addBindValue(project.id());
        assetQuery.addBindValue(assetKey);
        if (!assetQuery.exec())
            return rollbackQueryFailure(database, assetQuery);
    }

    if (!database.commit()) {
        database.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           database.lastError().text());
    }
    return DatabaseWriteResult::succeeded();
}

DatabaseValueResult<domain::ActiveProject> ActiveProjectRepository::load() const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(DatabaseErrorCode::Connection,
                                                                  connection.errorText());
    }

    QSqlQuery query(connection.database());
    if (!query.exec(QStringLiteral(
                "SELECT id, source_pattern_id, pattern_snapshot_json, current_round_index, "
                "current_step_index, current_repeat, created_at, updated_at "
                "FROM active_project WHERE singleton_key = 1"))) {
        return DatabaseValueResult<domain::ActiveProject>::failed(DatabaseErrorCode::Query,
                                                                  query.lastError().text());
    }
    if (!query.next()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
                DatabaseErrorCode::NotFound, QStringLiteral("Active Project 不存在"));
    }

    const QString projectId = query.value(0).toString();
    const QString sourcePatternId = query.value(1).toString();
    domain::SnapshotJsonResult snapshotResult =
            domain::PatternSnapshotJson::deserialize(query.value(2).toString());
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
            query.value(3).toInt(),
            query.value(4).toInt(),
            query.value(5).toInt(),
    };
    const domain::ValidationResult progressValidation =
            domain::PatternValidator::validateProgress(*snapshotResult.snapshot, progress);
    if (!progressValidation.isValid()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
                DatabaseErrorCode::InvalidData, progressValidation.issues().first().path);
    }

    QSet<QString> storedAssetKeys;
    QSqlQuery assetQuery(connection.database());
    assetQuery.prepare(QStringLiteral(
            "SELECT asset_key FROM active_project_asset_refs WHERE active_project_id = ?"));
    assetQuery.addBindValue(projectId);
    if (!assetQuery.exec()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(DatabaseErrorCode::Query,
                                                                  assetQuery.lastError().text());
    }
    while (assetQuery.next())
        storedAssetKeys.insert(assetQuery.value(0).toString());
    if (storedAssetKeys != snapshotAssetKeys(*snapshotResult.snapshot)) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
                DatabaseErrorCode::InvalidData,
                QStringLiteral("Project 图片资源引用与快照不一致"));
    }

    domain::ActiveProject project(projectId,
                                  sourcePatternId,
                                  std::move(*snapshotResult.snapshot),
                                  progress,
                                  query.value(6).toLongLong(),
                                  query.value(7).toLongLong());
    return DatabaseValueResult<domain::ActiveProject>::succeeded(std::move(project));
}

DatabaseWriteResult ActiveProjectRepository::updateProgress(
        const QString &projectId,
        const domain::ProjectProgress &progress,
        qint64 updatedAt) const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }
    QSqlDatabase &database = connection.database();
    if (!database.transaction()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           database.lastError().text());
    }

    DatabaseValueResult<domain::PatternSnapshot> snapshotResult = readSnapshot(database, projectId);
    if (!snapshotResult.isSuccess()) {
        database.rollback();
        return DatabaseWriteResult::failed(snapshotResult.error.code,
                                           snapshotResult.error.message);
    }
    const domain::ValidationResult validation =
            domain::PatternValidator::validateProgress(*snapshotResult.value, progress);
    if (!validation.isValid()) {
        database.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           validation.issues().first().path);
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
            "UPDATE active_project SET current_round_index = ?, current_step_index = ?, "
            "current_repeat = ?, updated_at = ? WHERE id = ? AND updated_at <= ?"));
    query.addBindValue(progress.roundIndex);
    query.addBindValue(progress.stepIndex);
    query.addBindValue(progress.currentRepeat);
    query.addBindValue(updatedAt);
    query.addBindValue(projectId);
    query.addBindValue(updatedAt);
    if (!query.exec())
        return rollbackQueryFailure(database, query);
    if (query.numRowsAffected() != 1) {
        database.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                           QStringLiteral("Project 不存在或更新时间倒退"));
    }
    if (!database.commit()) {
        database.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           database.lastError().text());
    }
    return DatabaseWriteResult::succeeded();
}

DatabaseWriteResult ActiveProjectRepository::remove(const QString &projectId) const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }

    QSqlQuery query(connection.database());
    query.prepare(QStringLiteral("DELETE FROM active_project WHERE id = ?"));
    query.addBindValue(projectId);
    if (!query.exec())
        return DatabaseWriteResult::failed(DatabaseErrorCode::Query, query.lastError().text());
    if (query.numRowsAffected() != 1) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Active Project 不存在"));
    }
    return DatabaseWriteResult::succeeded();
}

} // namespace gz::database
