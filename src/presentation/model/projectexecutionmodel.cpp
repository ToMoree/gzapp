#include "presentation/model/projectexecutionmodel.h"

#include <algorithm>
#include <utility>

namespace gz::presentation {
namespace {

const domain::StepExecutionState *stateFor(
        const QList<domain::StepExecutionState> &states, const QString &stepId)
{
    const auto iterator = std::find_if(states.cbegin(), states.cend(),
                                       [&stepId](const domain::StepExecutionState &state) {
                                           return state.stepId == stepId;
                                       });
    return iterator == states.cend() ? nullptr : &*iterator;
}

ProjectModelResult failed(database::DatabaseError error)
{
    return {ProjectModelOutcome::Failed, std::move(error)};
}

} // namespace

ProjectExecutionModel::ProjectExecutionModel(application::ProjectService &service)
    : m_service(service)
{
}

bool ProjectExecutionModel::hasProject() const noexcept
{
    return m_project.has_value();
}

const domain::ActiveProject *ProjectExecutionModel::project() const noexcept
{
    return m_project.has_value() ? &*m_project : nullptr;
}

QList<ProjectStepItem> ProjectExecutionModel::stepItems(qint64 now) const
{
    QList<ProjectStepItem> items;
    if (!m_project.has_value()) {
        return items;
    }

    const domain::ActiveProject &activeProject = *m_project;
    const domain::PatternSnapshot &snapshot = activeProject.patternSnapshot();
    bool afterCurrent = false;
    for (qsizetype roundIndex = 0; roundIndex < snapshot.rounds.size(); ++roundIndex) {
        const domain::Round &round = snapshot.rounds.at(roundIndex);
        for (qsizetype stepIndex = 0; stepIndex < round.steps.size(); ++stepIndex) {
            const domain::Step &step = round.steps.at(stepIndex);
            const int roundPosition = static_cast<int>(roundIndex);
            const int stepPosition = static_cast<int>(stepIndex);
            ProjectStepItem item;
            item.stepId = step.id;
            item.roundLabel = round.label;
            item.instruction = step.instruction;
            item.roundIndex = roundPosition;
            item.stepIndex = stepPosition;
            item.repeatTotal = step.repeatTotal;
            item.isCurrent = activeProject.progress().roundIndex == roundPosition
                    && activeProject.progress().stepIndex == stepPosition;
            item.canStart = afterCurrent;
            if (item.isCurrent) {
                afterCurrent = true;
            }

            const domain::StepExecutionState *state = stateFor(activeProject.stepStates(),
                                                                step.id);
            if (state != nullptr) {
                item.executionStatus = state->status;
                item.hasElapsedTime = state->hasStarted;
                item.elapsedMs = state->accumulatedElapsedMs;
                if (state->activeStartedAt.has_value() && now >= *state->activeStartedAt) {
                    item.elapsedMs += now - *state->activeStartedAt;
                }
                item.canRestart = !afterCurrent && !item.isCurrent
                        && state->status == domain::StepExecutionStatus::Completed;
            }
            items.append(std::move(item));
        }
    }
    return items;
}

ProjectModelResult ProjectExecutionModel::load()
{
    auto result = m_service.load();
    if (!result.isSuccess()
            && result.error.code == database::DatabaseErrorCode::NotFound) {
        m_project.reset();
        return {ProjectModelOutcome::NoActiveProject, {}};
    }
    return update(std::move(result));
}

database::DatabaseValueResult<QList<domain::ActiveProject>> ProjectExecutionModel::loadAll() const
{
    return m_service.loadAll();
}

ProjectModelResult ProjectExecutionModel::switchTo(const QString &projectId)
{
    return update(m_service.switchTo(projectId));
}

ProjectModelResult ProjectExecutionModel::start(const QString &patternId)
{
    return update(m_service.start(patternId));
}

ProjectModelResult ProjectExecutionModel::moveNext()
{
    return transition(m_service.moveNext());
}

ProjectModelResult ProjectExecutionModel::movePrevious()
{
    return transition(m_service.movePrevious());
}

ProjectModelResult ProjectExecutionModel::jumpTo(int roundIndex, int stepIndex)
{
    return transition(m_service.jumpTo(roundIndex, stepIndex));
}

ProjectModelResult ProjectExecutionModel::restartFrom(int roundIndex, int stepIndex)
{
    return transition(m_service.restartFrom(roundIndex, stepIndex));
}

ProjectModelResult ProjectExecutionModel::pauseTiming()
{
    return update(m_service.pauseTiming());
}

ProjectModelResult ProjectExecutionModel::resumeTiming()
{
    return update(m_service.resumeTiming());
}

ProjectModelResult ProjectExecutionModel::finish()
{
    const database::DatabaseWriteResult result = m_service.finish();
    if (!result.success) {
        return failed(result.error);
    }
    m_project.reset();
    return {ProjectModelOutcome::Finished, {}};
}

ProjectModelResult ProjectExecutionModel::finishAndRestart()
{
    if (!m_project.has_value()) {
        return failed({database::DatabaseErrorCode::NotFound,
                       QStringLiteral("没有正在进行的 Project")});
    }
    const QString patternId = m_project->sourcePatternId();
    const database::DatabaseWriteResult finished = m_service.finish();
    if (!finished.success) {
        return failed(finished.error);
    }
    m_project.reset();
    return update(m_service.start(patternId));
}

ProjectModelResult ProjectExecutionModel::abandon()
{
    const database::DatabaseWriteResult result = m_service.abandon();
    if (!result.success) {
        return failed(result.error);
    }
    m_project.reset();
    return {ProjectModelOutcome::Abandoned, {}};
}

ProjectModelResult ProjectExecutionModel::update(
        database::DatabaseValueResult<domain::ActiveProject> result)
{
    if (!result.isSuccess()) {
        return failed(result.error);
    }
    m_project = std::move(*result.value);
    return {ProjectModelOutcome::Updated, {}};
}

ProjectModelResult ProjectExecutionModel::transition(
        application::ProjectTransitionResult result)
{
    if (result.error.isError()) {
        return failed(std::move(result.error));
    }
    if (result.project.has_value()) {
        m_project = std::move(*result.project);
    }

    switch (result.outcome) {
    case domain::NavigationOutcome::Moved:
        return {ProjectModelOutcome::Updated, {}};
    case domain::NavigationOutcome::AtBeginning:
        return {ProjectModelOutcome::AtBeginning, {}};
    case domain::NavigationOutcome::CompletionRequired:
        return {ProjectModelOutcome::CompletionRequired, {}};
    case domain::NavigationOutcome::Invalid:
        return failed({database::DatabaseErrorCode::InvalidData,
                       QStringLiteral("Project 位置变更无效")});
    }
    return failed({database::DatabaseErrorCode::InvalidData,
                   QStringLiteral("未知的 Project 位置变更结果")});
}

} // namespace gz::presentation
