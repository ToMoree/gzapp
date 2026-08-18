#include "application/projectservice.h"

#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/completionsummaryrepository.h"
#include "database/sp_call/patternrepository.h"
#include "domain/patternvalidator.h"

#include <QDateTime>
#include <QUuid>

namespace gz::application {
namespace {

qint64 currentTime()
{
    return QDateTime::currentMSecsSinceEpoch();
}

QString createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString stepIdAt(const domain::PatternSnapshot& snapshot,
                 const domain::ProjectProgress& progress)
{
    return snapshot.rounds.at(progress.roundIndex).steps.at(progress.stepIndex).id;
}

int stateIndex(const QList<domain::StepExecutionState>& states, const QString& stepId)
{
    for (qsizetype index = 0; index < states.size(); ++index) {
        if (states.at(index).stepId == stepId) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

int activeStateIndex(const QList<domain::StepExecutionState>& states)
{
    for (qsizetype index = 0; index < states.size(); ++index) {
        if (states.at(index).status == domain::StepExecutionStatus::Active) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

bool stopInterval(domain::StepExecutionState& state, qint64 now)
{
    if (!state.activeStartedAt.has_value()) {
        return true;
    }
    if (now < *state.activeStartedAt) {
        return false;
    }
    state.accumulatedElapsedMs += now - *state.activeStartedAt;
    state.activeStartedAt.reset();
    return true;
}

bool activateStep(QList<domain::StepExecutionState>& states,
                  const QString& stepId,
                  qint64 now)
{
    const int index = stateIndex(states, stepId);
    if (index < 0) {
        states.append({stepId, domain::StepExecutionStatus::Active, true, 0, now});
        return true;
    }
    domain::StepExecutionState& state = states[index];
    state.status = domain::StepExecutionStatus::Active;
    state.hasStarted = true;
    state.activeStartedAt = now;
    return true;
}

QList<domain::ProjectProgress> flattenedSteps(const domain::PatternSnapshot& snapshot)
{
    QList<domain::ProjectProgress> positions;
    for (qsizetype roundIndex = 0; roundIndex < snapshot.rounds.size(); ++roundIndex) {
        const domain::Round& round = snapshot.rounds.at(roundIndex);
        for (qsizetype stepIndex = 0; stepIndex < round.steps.size(); ++stepIndex) {
            positions.append({static_cast<int>(roundIndex), static_cast<int>(stepIndex), 1});
        }
    }
    return positions;
}

ProjectTransitionResult failed(database::DatabaseError error)
{
    return {domain::NavigationOutcome::Invalid, std::nullopt, std::move(error)};
}

} // namespace

ProjectService::ProjectService(database::PatternRepository& patternRepository,
                               database::ActiveProjectRepository& projectRepository,
                               Clock clock,
                               IdGenerator idGenerator)
    : m_patternRepository(patternRepository)
    , m_projectRepository(projectRepository)
    , m_clock(clock ? std::move(clock) : Clock(currentTime))
    , m_idGenerator(idGenerator ? std::move(idGenerator) : IdGenerator(createId))
{
}

ProjectService::ProjectService(database::PatternRepository& patternRepository,
                               database::ActiveProjectRepository& projectRepository,
                               database::CompletionSummaryRepository& completionRepository,
                               Clock clock,
                               IdGenerator idGenerator)
    : ProjectService(patternRepository, projectRepository, std::move(clock),
                     std::move(idGenerator))
{
    m_completionRepository = &completionRepository;
}

database::DatabaseValueResult<domain::ActiveProject> ProjectService::start(
    const QString& patternId) const
{
    const auto patternResult = m_patternRepository.load(patternId);
    if (!patternResult.isSuccess()) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            patternResult.error.code, patternResult.error.message);
    }
    const domain::ValidationResult validation =
        domain::PatternValidator::validateForProject(*patternResult.value);
    if (!validation.isValid()) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            database::DatabaseErrorCode::InvalidData,
            validation.issues().first().path);
    }

    const qint64 now = m_clock();
    const QString projectId = m_idGenerator();
    if (now < 0 || projectId.isEmpty()) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("Project 标识或系统时间无效"));
    }
    const domain::Pattern& pattern = *patternResult.value;
    domain::PatternSnapshot snapshot{domain::PatternSnapshot::kCurrentSchemaVersion,
                                     pattern.id,
                                     pattern.name,
                                     pattern.rounds,
                                     pattern.imageCards,
                                     pattern.hookSize,
                                     pattern.yarnName,
                                     pattern.yarnColors,
                                     pattern.notes};
    const QString firstStepId = snapshot.rounds.first().steps.first().id;
    domain::ActiveProject project(projectId,
                                  pattern.id,
                                  std::move(snapshot),
                                  {0, 0, 1},
                                  now,
                                  now,
                                  {{firstStepId,
                                    domain::StepExecutionStatus::Active,
                                    true,
                                    0,
                                    now}});
    const auto created = m_projectRepository.create(project);
    if (!created.success) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            created.error.code, created.error.message);
    }
    return database::DatabaseValueResult<domain::ActiveProject>::succeeded(std::move(project));
}

database::DatabaseValueResult<domain::ActiveProject> ProjectService::load() const
{
    return m_projectRepository.load();
}

database::DatabaseValueResult<QList<domain::ActiveProject>> ProjectService::loadAll() const
{
    return m_projectRepository.loadAll();
}

database::DatabaseValueResult<domain::ActiveProject> ProjectService::switchTo(
    const QString &projectId) const
{
    const qint64 now = m_clock();
    const auto switched = m_projectRepository.activate(projectId, now);
    if (!switched.success) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            switched.error.code, switched.error.message);
    }
    return m_projectRepository.load(projectId);
}

ProjectTransitionResult ProjectService::moveNext() const
{
    return move(true);
}

ProjectTransitionResult ProjectService::movePrevious() const
{
    return move(false);
}

ProjectTransitionResult ProjectService::move(bool forward) const
{
    auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return failed(loaded.error);
    }
    domain::ActiveProject project = std::move(*loaded.value);
    const domain::NavigationResult navigation = forward
        ? domain::ProgressNavigator::moveNext(project.patternSnapshot(), project.progress())
        : domain::ProgressNavigator::movePrevious(project.patternSnapshot(), project.progress());
    if (navigation.outcome != domain::NavigationOutcome::Moved) {
        return {navigation.outcome, std::move(project), {}};
    }

    const qint64 now = m_clock();
    if (now < project.updatedAt()) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("系统时间早于上次保存时间")});
    }
    QList<domain::StepExecutionState> states = project.stepStates();
    const QString oldStepId = stepIdAt(project.patternSnapshot(), project.progress());
    const QString newStepId = stepIdAt(project.patternSnapshot(), navigation.position);
    if (oldStepId != newStepId) {
        const int activeIndex = activeStateIndex(states);
        if (activeIndex < 0 || !stopInterval(states[activeIndex], now)) {
            return failed({database::DatabaseErrorCode::InvalidData,
                           QStringLiteral("Active Step 计时状态无效")});
        }
        states[activeIndex].status = domain::StepExecutionStatus::Completed;
        activateStep(states, newStepId, now);
    }
    project.updateExecution(navigation.position, std::move(states), now);
    const auto saved = m_projectRepository.updateExecutionState(project);
    if (!saved.success) {
        return failed(saved.error);
    }
    return {domain::NavigationOutcome::Moved, std::move(project), {}};
}

ProjectTransitionResult ProjectService::jumpTo(int roundIndex, int stepIndex) const
{
    auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return failed(loaded.error);
    }
    domain::ActiveProject project = std::move(*loaded.value);
    const QList<domain::ProjectProgress> positions = flattenedSteps(project.patternSnapshot());
    const domain::ProjectProgress target{roundIndex, stepIndex, 1};
    const int currentOrdinal = positions.indexOf(
        {project.progress().roundIndex, project.progress().stepIndex, 1});
    const int targetOrdinal = positions.indexOf(target);
    if (currentOrdinal < 0 || targetOrdinal <= currentOrdinal) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("仅允许跳到当前步骤之后的 Step")});
    }

    const qint64 now = m_clock();
    if (now < project.updatedAt()) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("系统时间早于上次保存时间")});
    }
    QList<domain::StepExecutionState> states = project.stepStates();
    const int activeIndex = activeStateIndex(states);
    if (activeIndex < 0 || !stopInterval(states[activeIndex], now)) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("Active Step 计时状态无效")});
    }
    states[activeIndex].status = domain::StepExecutionStatus::Completed;
    for (int ordinal = currentOrdinal + 1; ordinal < targetOrdinal; ++ordinal) {
        const QString skippedId = stepIdAt(project.patternSnapshot(), positions.at(ordinal));
        if (stateIndex(states, skippedId) < 0) {
            states.append({skippedId, domain::StepExecutionStatus::Skipped, false, 0, std::nullopt});
        }
    }
    activateStep(states, stepIdAt(project.patternSnapshot(), target), now);
    project.updateExecution(target, std::move(states), now);
    const auto saved = m_projectRepository.updateExecutionState(project);
    if (!saved.success) {
        return failed(saved.error);
    }
    return {domain::NavigationOutcome::Moved, std::move(project), {}};
}

ProjectTransitionResult ProjectService::restartFrom(int roundIndex, int stepIndex) const
{
    auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return failed(loaded.error);
    }
    domain::ActiveProject project = std::move(*loaded.value);
    const QList<domain::ProjectProgress> positions = flattenedSteps(project.patternSnapshot());
    const domain::ProjectProgress target{roundIndex, stepIndex, 1};
    const int currentOrdinal = positions.indexOf(
        {project.progress().roundIndex, project.progress().stepIndex, 1});
    const int targetOrdinal = positions.indexOf(target);
    if (targetOrdinal < 0 || targetOrdinal >= currentOrdinal) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("仅允许重新开始当前步骤之前的已完成 Step")});
    }

    const qint64 now = m_clock();
    if (now < project.updatedAt()) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("系统时间早于上次保存时间")});
    }
    QList<domain::StepExecutionState> states = project.stepStates();
    const int activeIndex = activeStateIndex(states);
    if (activeIndex < 0 || !stopInterval(states[activeIndex], now)) {
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("Active Step 计时状态无效")});
    }
    for (int ordinal = targetOrdinal; ordinal < positions.size(); ++ordinal) {
        const int index = stateIndex(states,
                                     stepIdAt(project.patternSnapshot(), positions.at(ordinal)));
        if (index >= 0) {
            states.removeAt(index);
        }
    }
    activateStep(states, stepIdAt(project.patternSnapshot(), target), now);
    project.updateExecution(target, std::move(states), now);
    const auto saved = m_projectRepository.updateExecutionState(project);
    if (!saved.success) {
        return failed(saved.error);
    }
    return {domain::NavigationOutcome::Moved, std::move(project), {}};
}

database::DatabaseValueResult<domain::ActiveProject> ProjectService::pauseTiming() const
{
    auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return loaded;
    }
    domain::ActiveProject project = std::move(*loaded.value);
    QList<domain::StepExecutionState> states = project.stepStates();
    const int index = activeStateIndex(states);
    const qint64 now = m_clock();
    if (index < 0 || now < project.updatedAt() || !stopInterval(states[index], now)) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("Active Step 计时状态无效"));
    }
    project.updateExecution(project.progress(), std::move(states), now);
    return persist(std::move(project));
}

database::DatabaseValueResult<domain::ActiveProject> ProjectService::resumeTiming() const
{
    auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return loaded;
    }
    domain::ActiveProject project = std::move(*loaded.value);
    QList<domain::StepExecutionState> states = project.stepStates();
    const int index = activeStateIndex(states);
    const qint64 now = m_clock();
    if (index < 0 || now < project.updatedAt()) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("Active Step 计时状态无效"));
    }
    // 异常退出可能留下未关闭的计时间隔；恢复时从当前时刻开启新区间，
    // 既不把离线时间计入，也允许前台状态通知重复到达。
    states[index].activeStartedAt = now;
    project.updateExecution(project.progress(), std::move(states), now);
    return persist(std::move(project));
}

database::DatabaseValueResult<domain::ActiveProject> ProjectService::persist(
    domain::ActiveProject project) const
{
    const auto saved = m_projectRepository.updateExecutionState(project);
    if (!saved.success) {
        return database::DatabaseValueResult<domain::ActiveProject>::failed(
            saved.error.code, saved.error.message);
    }
    return database::DatabaseValueResult<domain::ActiveProject>::succeeded(std::move(project));
}

database::DatabaseWriteResult ProjectService::finish() const
{
    const auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return database::DatabaseWriteResult::failed(loaded.error.code, loaded.error.message);
    }
    const auto next = domain::ProgressNavigator::moveNext(
        loaded.value->patternSnapshot(), loaded.value->progress());
    if (next.outcome != domain::NavigationOutcome::CompletionRequired) {
        return database::DatabaseWriteResult::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("Project 尚未到达最终位置"));
    }
    if (m_completionRepository == nullptr) {
        return m_projectRepository.remove(loaded.value->id());
    }

    const qint64 now = m_clock();
    if (now < loaded.value->updatedAt()) {
        return database::DatabaseWriteResult::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("系统时间早于上次保存时间"));
    }
    qint64 totalElapsedMs = 0;
    for (domain::StepExecutionState state : loaded.value->stepStates()) {
        if (!stopInterval(state, now)) {
            return database::DatabaseWriteResult::failed(
                database::DatabaseErrorCode::InvalidData,
                QStringLiteral("Active Step 计时状态无效"));
        }
        totalElapsedMs += state.accumulatedElapsedMs;
    }
    const QString summaryId = m_idGenerator();
    if (summaryId.trimmed().isEmpty()) {
        return database::DatabaseWriteResult::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("无法生成完成摘要标识"));
    }
    return m_completionRepository->completeProject(
        loaded.value->id(),
        {summaryId, loaded.value->sourcePatternId(), now, totalElapsedMs});
}

database::DatabaseWriteResult ProjectService::abandon() const
{
    const auto loaded = m_projectRepository.load();
    if (!loaded.isSuccess()) {
        return database::DatabaseWriteResult::failed(loaded.error.code, loaded.error.message);
    }
    return m_projectRepository.remove(loaded.value->id());
}

} // namespace gz::application
