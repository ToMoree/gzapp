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

QString statusToString(domain::StepExecutionStatus status)
{
    switch (status) {
    case domain::StepExecutionStatus::Active:
        return QStringLiteral("active");
    case domain::StepExecutionStatus::Completed:
        return QStringLiteral("completed");
    case domain::StepExecutionStatus::Skipped:
        return QStringLiteral("skipped");
    }
    return {};
}

bool statusFromString(const QString& value, domain::StepExecutionStatus& status)
{
    if (value == QStringLiteral("active")) {
        status = domain::StepExecutionStatus::Active;
        return true;
    }
    if (value == QStringLiteral("completed")) {
        status = domain::StepExecutionStatus::Completed;
        return true;
    }
    if (value == QStringLiteral("skipped")) {
        status = domain::StepExecutionStatus::Skipped;
        return true;
    }
    return false;
}

bool projectStatusFromString(const QString &value, domain::ProjectStatus &status)
{
    if (value == QStringLiteral("active")) { status = domain::ProjectStatus::Active; return true; }
    if (value == QStringLiteral("paused")) { status = domain::ProjectStatus::Paused; return true; }
    return false;
}

QString currentStepId(const domain::PatternSnapshot& snapshot,
                      const domain::ProjectProgress& progress)
{
    return snapshot.rounds.at(progress.roundIndex).steps.at(progress.stepIndex).id;
}

bool validStepStates(const domain::ActiveProject& project)
{
    QSet<QString> snapshotStepIds;
    for (const domain::Round& round : project.patternSnapshot().rounds) {
        for (const domain::Step& step : round.steps) {
            snapshotStepIds.insert(step.id);
        }
    }

    QSet<QString> stateStepIds;
    QString activeStepId;
    int activeCount = 0;
    for (const domain::StepExecutionState& state : project.stepStates()) {
        if (state.stepId.isEmpty() || !snapshotStepIds.contains(state.stepId)
            || stateStepIds.contains(state.stepId) || state.accumulatedElapsedMs < 0
            || (state.activeStartedAt.has_value() && *state.activeStartedAt < 0)) {
            return false;
        }
        stateStepIds.insert(state.stepId);

        if (state.status == domain::StepExecutionStatus::Active) {
            ++activeCount;
            activeStepId = state.stepId;
            if (!state.hasStarted) {
                return false;
            }
        } else if (state.activeStartedAt.has_value()) {
            return false;
        }

        if (state.status == domain::StepExecutionStatus::Completed && !state.hasStarted) {
            return false;
        }
        if (state.status == domain::StepExecutionStatus::Skipped
            && (state.hasStarted || state.accumulatedElapsedMs != 0)) {
            return false;
        }
    }
    if (project.status() == domain::ProjectStatus::Paused) {
        for (const domain::StepExecutionState &state : project.stepStates()) {
            if (state.activeStartedAt.has_value()) return false;
        }
    }
    return activeCount == 1
        && activeStepId == currentStepId(project.patternSnapshot(), project.progress());
}

DatabaseWriteResult insertStepStates(Query& query, const domain::ActiveProject& project)
{
    qint64 insertedRows = 0;
    for (const domain::StepExecutionState& state : project.stepStates()) {
        const QVariant activeStartedAt = state.activeStartedAt.has_value()
            ? QVariant::fromValue(*state.activeStartedAt)
            : QVariant(QMetaType::fromType<qint64>());
        const auto inserted = query.execute({QStringLiteral(
            "INSERT INTO project_step_states("
            "project_id, step_id, status, has_started, accumulated_elapsed_ms, "
            "active_started_at) VALUES(?, ?, ?, ?, ?, ?)"),
            {project.id(), state.stepId, statusToString(state.status),
             state.hasStarted ? 1 : 0, state.accumulatedElapsedMs, activeStartedAt}});
        if (!inserted.success) {
            return DatabaseWriteResult::failed(inserted.error.code, inserted.error.message);
        }
        insertedRows += inserted.rowsAffected;
    }
    return DatabaseWriteResult::succeeded(insertedRows);
}

DatabaseValueResult<domain::PatternSnapshot> readSnapshot(Query& query,
                                                          const QString& projectId)
{
    const auto result = query.execute({QStringLiteral(
        "SELECT pattern_snapshot_json FROM projects WHERE id = ?"), {projectId}});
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
        || project.createdAt() < 0 || project.updatedAt() < project.createdAt()
        || project.status() != domain::ProjectStatus::Active || !validStepStates(project)) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("Active Project 字段无效"));
    }

    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query switchQuery(transaction, QStringLiteral("projects"), QStringLiteral("id"));
    const auto stopped = switchQuery.execute({QStringLiteral(
        "UPDATE project_step_states SET accumulated_elapsed_ms = "
        "accumulated_elapsed_ms + CASE WHEN ? >= active_started_at "
        "THEN ? - active_started_at ELSE 0 END, active_started_at = NULL "
        "WHERE active_started_at IS NOT NULL AND project_id IN "
        "(SELECT id FROM projects WHERE status = 'active')"),
        {project.createdAt(), project.createdAt()}});
    if (!stopped.success) return failedFrom(stopped);
    const auto paused = switchQuery.execute({QStringLiteral(
        "UPDATE projects SET status = 'paused', updated_at = ? WHERE status = 'active'"),
        {project.createdAt()}});
    if (!paused.success) return failedFrom(paused);

    Query projectQuery(transaction, QStringLiteral("projects"), QStringLiteral("id"));
    const auto inserted = projectQuery.execute({QStringLiteral(
        "INSERT INTO projects("
        "id, source_pattern_id, pattern_snapshot_json, current_round_index, "
        "current_step_index, current_repeat, status, created_at, updated_at) "
        "VALUES(?, ?, ?, ?, ?, ?, 'active', ?, ?)"),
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

    Query assetQuery(transaction, QStringLiteral("project_asset_refs"));
    for (const QString& assetKey : snapshotAssetKeys(project.patternSnapshot())) {
        const auto assetInserted = assetQuery.execute({QStringLiteral(
            "INSERT INTO project_asset_refs(project_id, asset_key) VALUES(?, ?)"),
            {project.id(), assetKey}});
        if (!assetInserted.success) {
            return failedFrom(assetInserted);
        }
    }

    Query stateQuery(transaction, QStringLiteral("project_step_states"));
    const auto statesInserted = insertStepStates(stateQuery, project);
    if (!statesInserted.success) {
        return statesInserted;
    }

    const auto committed = transaction.commit();
    return committed.success
        ? DatabaseWriteResult::succeeded(inserted.rowsAffected)
        : committed;
}

DatabaseValueResult<domain::ActiveProject> ActiveProjectRepository::load() const
{
    Query query(QStringLiteral("projects"), QStringLiteral("id"));
    const auto active = query.execute({QStringLiteral(
        "SELECT id FROM projects WHERE status = 'active'"), {}});
    if (!active.success) {
        return DatabaseValueResult<domain::ActiveProject>::failed(active.error.code,
                                                                  active.error.message);
    }
    if (active.rows.isEmpty()) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::NotFound, QStringLiteral("Active Project 不存在"));
    }
    return load(active.rows.first().value(QStringLiteral("id")).toString());
}

DatabaseValueResult<domain::ActiveProject> ActiveProjectRepository::load(
    const QString &requestedProjectId) const
{
    Query query(QStringLiteral("projects"), QStringLiteral("id"));
    const auto result = query.execute({QStringLiteral(
        "SELECT id, source_pattern_id, pattern_snapshot_json, current_round_index, "
        "current_step_index, current_repeat, status, created_at, updated_at "
        "FROM projects WHERE id = ?"), {requestedProjectId}});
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
        "SELECT asset_key FROM project_asset_refs WHERE project_id = ?"),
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


    const auto stateRows = query.execute({QStringLiteral(
        "SELECT step_id, status, has_started, accumulated_elapsed_ms, active_started_at "
        "FROM project_step_states WHERE project_id = ?"), {projectId}});
    if (!stateRows.success) {
        return DatabaseValueResult<domain::ActiveProject>::failed(stateRows.error.code,
                                                                  stateRows.error.message);
    }
    QList<domain::StepExecutionState> stepStates;
    stepStates.reserve(stateRows.rows.size());
    for (const QVariantMap& stateRow : stateRows.rows) {
        domain::StepExecutionState state;
        state.stepId = stateRow.value(QStringLiteral("step_id")).toString();
        if (!statusFromString(stateRow.value(QStringLiteral("status")).toString(),
                              state.status)) {
            return DatabaseValueResult<domain::ActiveProject>::failed(
                DatabaseErrorCode::InvalidData, QStringLiteral("Step 执行状态无效"));
        }
        state.hasStarted = stateRow.value(QStringLiteral("has_started")).toBool();
        state.accumulatedElapsedMs =
            stateRow.value(QStringLiteral("accumulated_elapsed_ms")).toLongLong();
        const QVariant startedAt = stateRow.value(QStringLiteral("active_started_at"));
        if (!startedAt.isNull()) {
            state.activeStartedAt = startedAt.toLongLong();
        }
        stepStates.append(std::move(state));
    }

    domain::ProjectStatus projectStatus;
    if (!projectStatusFromString(row.value(QStringLiteral("status")).toString(), projectStatus)) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::InvalidData, QStringLiteral("Project 状态无效"));
    }
    domain::ActiveProject project(projectId,
                                  sourcePatternId,
                                  std::move(*snapshotResult.snapshot),
                                  progress,
                                  row.value(QStringLiteral("created_at")).toLongLong(),
                                  row.value(QStringLiteral("updated_at")).toLongLong(),
                                  std::move(stepStates),
                                  projectStatus);
    if (!validStepStates(project)) {
        return DatabaseValueResult<domain::ActiveProject>::failed(
            DatabaseErrorCode::InvalidData,
            QStringLiteral("Active Project Step 状态与当前位置不一致"));
    }
    return DatabaseValueResult<domain::ActiveProject>::succeeded(std::move(project));
}

DatabaseValueResult<QList<domain::ActiveProject>> ActiveProjectRepository::loadAll() const
{
    Query query(QStringLiteral("projects"), QStringLiteral("id"));
    const auto ids = query.execute({QStringLiteral(
        "SELECT id FROM projects ORDER BY updated_at DESC"), {}});
    if (!ids.success) {
        return DatabaseValueResult<QList<domain::ActiveProject>>::failed(ids.error.code,
                                                                         ids.error.message);
    }
    QList<domain::ActiveProject> projects;
    projects.reserve(ids.rows.size());
    for (const QVariantMap &row : ids.rows) {
        auto loaded = load(row.value(QStringLiteral("id")).toString());
        if (!loaded.isSuccess()) {
            return DatabaseValueResult<QList<domain::ActiveProject>>::failed(
                loaded.error.code, loaded.error.message);
        }
        projects.append(std::move(*loaded.value));
    }
    return DatabaseValueResult<QList<domain::ActiveProject>>::succeeded(std::move(projects));
}

DatabaseWriteResult ActiveProjectRepository::activate(const QString &projectId,
                                                       qint64 updatedAt) const
{
    if (projectId.trimmed().isEmpty() || updatedAt < 0) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("Project 标识或时间无效"));
    }
    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query query(transaction, QStringLiteral("projects"), QStringLiteral("id"));
    const auto target = query.execute({QStringLiteral(
        "SELECT status FROM projects WHERE id = ?"), {projectId}});
    if (!target.success) return failedFrom(target);
    if (target.rows.isEmpty()) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Project 不存在"));
    }
    if (target.rows.first().value(QStringLiteral("status")).toString() == QStringLiteral("active")) {
        transaction.rollback();
        return DatabaseWriteResult::succeeded(0);
    }
    const auto stopped = query.execute({QStringLiteral(
        "UPDATE project_step_states SET accumulated_elapsed_ms = "
        "accumulated_elapsed_ms + CASE WHEN ? >= active_started_at "
        "THEN ? - active_started_at ELSE 0 END, active_started_at = NULL "
        "WHERE active_started_at IS NOT NULL AND project_id IN "
        "(SELECT id FROM projects WHERE status = 'active')"), {updatedAt, updatedAt}});
    if (!stopped.success) return failedFrom(stopped);
    const auto paused = query.execute({QStringLiteral(
        "UPDATE projects SET status = 'paused', updated_at = ? WHERE status = 'active'"),
        {updatedAt}});
    if (!paused.success) return failedFrom(paused);
    const auto activated = query.execute({QStringLiteral(
        "UPDATE projects SET status = 'active', updated_at = ? WHERE id = ?"),
        {updatedAt, projectId}});
    if (!activated.success || activated.rowsAffected != 1) {
        if (!activated.success) return failedFrom(activated);
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                           QStringLiteral("Project 切换失败"));
    }
    const auto timer = query.execute({QStringLiteral(
        "UPDATE project_step_states SET active_started_at = ? "
        "WHERE project_id = ? AND status = 'active'"), {updatedAt, projectId}});
    if (!timer.success || timer.rowsAffected != 1) {
        if (!timer.success) return failedFrom(timer);
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("Project 当前 Step 无效"));
    }
    return transaction.commit();
}

DatabaseValueResult<bool> ActiveProjectRepository::existsForPattern(
    const QString &patternId) const
{
    Query query(QStringLiteral("projects"), QStringLiteral("id"));
    const auto result = query.execute({QStringLiteral(
        "SELECT 1 AS found FROM projects WHERE source_pattern_id = ? LIMIT 1"), {patternId}});
    if (!result.success) {
        return DatabaseValueResult<bool>::failed(result.error.code, result.error.message);
    }
    return DatabaseValueResult<bool>::succeeded(!result.rows.isEmpty());
}

DatabaseWriteResult ActiveProjectRepository::updateExecutionState(
    const domain::ActiveProject& project) const
{
    const domain::ValidationResult validation =
        domain::PatternValidator::validateProgress(project.patternSnapshot(), project.progress());
    if (!validation.isValid() || project.id().isEmpty()
        || project.updatedAt() < project.createdAt() || !validStepStates(project)) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("Project 执行状态无效"));
    }

    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query projectQuery(transaction, QStringLiteral("projects"), QStringLiteral("id"));
    const auto updated = projectQuery.execute({QStringLiteral(
        "UPDATE projects SET current_round_index = ?, current_step_index = ?, "
        "current_repeat = ?, updated_at = ? WHERE id = ? AND updated_at <= ?"),
        {project.progress().roundIndex, project.progress().stepIndex,
         project.progress().currentRepeat, project.updatedAt(), project.id(),
         project.updatedAt()}});
    if (!updated.success) {
        return failedFrom(updated);
    }
    if (updated.rowsAffected != 1) {
        transaction.rollback();
        return DatabaseWriteResult::failed(
            DatabaseErrorCode::Conflict,
            QStringLiteral("Project 不存在或更新时间倒退"));
    }

    Query stateQuery(transaction, QStringLiteral("project_step_states"));
    const auto deleted = stateQuery.execute({QStringLiteral(
        "DELETE FROM project_step_states WHERE project_id = ?"),
        {project.id()}});
    if (!deleted.success) {
        return failedFrom(deleted);
    }
    const auto inserted = insertStepStates(stateQuery, project);
    if (!inserted.success) {
        return inserted;
    }

    const auto committed = transaction.commit();
    return committed.success
        ? DatabaseWriteResult::succeeded(updated.rowsAffected)
        : committed;
}

DatabaseWriteResult ActiveProjectRepository::updateProgress(
    const QString& projectId, const domain::ProjectProgress& progress, qint64 updatedAt) const
{
    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    Query query(transaction, QStringLiteral("projects"), QStringLiteral("id"));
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

    const auto currentPosition = query.execute({QStringLiteral(
        "SELECT current_round_index, current_step_index "
        "FROM projects WHERE id = ?"), {projectId}});
    if (!currentPosition.success) {
        return failedFrom(currentPosition);
    }
    if (currentPosition.rows.size() != 1) {
        transaction.rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Active Project 不存在"));
    }
    const domain::ProjectProgress storedProgress{
        currentPosition.rows.first().value(QStringLiteral("current_round_index")).toInt(),
        currentPosition.rows.first().value(QStringLiteral("current_step_index")).toInt(),
        1,
    };
    const domain::ValidationResult storedValidation =
        domain::PatternValidator::validateProgress(*snapshotResult.value, storedProgress);
    if (!storedValidation.isValid()
        || currentStepId(*snapshotResult.value, storedProgress)
            != currentStepId(*snapshotResult.value, progress)) {
        transaction.rollback();
        return DatabaseWriteResult::failed(
            DatabaseErrorCode::InvalidData,
            QStringLiteral("跨 Step 更新必须同时保存执行状态"));
    }

    const auto updated = query.execute({QStringLiteral(
        "UPDATE projects SET current_round_index = ?, current_step_index = ?, "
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
    Query query(QStringLiteral("projects"), QStringLiteral("id"));
    const auto result = query.execute(
        {QStringLiteral("DELETE FROM projects WHERE id = ?"), {projectId}});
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
