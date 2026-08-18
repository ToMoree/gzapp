#pragma once

#include "application/projectservice.h"
#include "domain/stepexecutionstate.h"

#include <QList>
#include <QString>
#include <QtTypes>

#include <optional>

namespace gz::presentation {

enum class ProjectModelOutcome
{
    Updated,
    NoActiveProject,
    AtBeginning,
    CompletionRequired,
    Finished,
    Abandoned,
    Failed,
};

struct ProjectModelResult
{
    ProjectModelOutcome outcome = ProjectModelOutcome::Failed;
    database::DatabaseError error;

    [[nodiscard]] bool isSuccess() const noexcept
    {
        return outcome != ProjectModelOutcome::Failed && !error.isError();
    }
};

struct ProjectStepItem
{
    QString stepId;
    QString roundLabel;
    QString instruction;
    int roundIndex = 0;
    int stepIndex = 0;
    int repeatTotal = 1;
    bool isCurrent = false;
    bool canStart = false;
    bool canRestart = false;
    std::optional<domain::StepExecutionStatus> executionStatus;
    bool hasElapsedTime = false;
    qint64 elapsedMs = 0;

    bool operator==(const ProjectStepItem &) const = default;
};

class ProjectExecutionModel
{
public:
    explicit ProjectExecutionModel(application::ProjectService &service);

    [[nodiscard]] bool hasProject() const noexcept;
    [[nodiscard]] const domain::ActiveProject *project() const noexcept;
    [[nodiscard]] QList<ProjectStepItem> stepItems(qint64 now) const;

    [[nodiscard]] ProjectModelResult load();
    [[nodiscard]] database::DatabaseValueResult<QList<domain::ActiveProject>> loadAll() const;
    [[nodiscard]] ProjectModelResult switchTo(const QString &projectId);
    [[nodiscard]] ProjectModelResult start(const QString &patternId);
    [[nodiscard]] ProjectModelResult moveNext();
    [[nodiscard]] ProjectModelResult movePrevious();
    [[nodiscard]] ProjectModelResult jumpTo(int roundIndex, int stepIndex);
    [[nodiscard]] ProjectModelResult restartFrom(int roundIndex, int stepIndex);
    [[nodiscard]] ProjectModelResult pauseTiming();
    [[nodiscard]] ProjectModelResult resumeTiming();
    [[nodiscard]] ProjectModelResult finish();
    [[nodiscard]] ProjectModelResult finishAndRestart();
    [[nodiscard]] ProjectModelResult abandon();

private:
    [[nodiscard]] ProjectModelResult update(
            database::DatabaseValueResult<domain::ActiveProject> result);
    [[nodiscard]] ProjectModelResult transition(
            application::ProjectTransitionResult result);

    application::ProjectService &m_service;
    std::optional<domain::ActiveProject> m_project;
};

} // namespace gz::presentation
