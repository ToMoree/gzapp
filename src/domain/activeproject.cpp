#include "domain/activeproject.h"

#include <utility>

namespace gz::domain {

ActiveProject::ActiveProject(QString id,
                             QString sourcePatternId,
                             PatternSnapshot patternSnapshot,
                             ProjectProgress progress,
                             qint64 createdAt,
                             qint64 updatedAt,
                             QList<StepExecutionState> stepStates,
                             ProjectStatus status)
    : m_id(std::move(id))
    , m_sourcePatternId(std::move(sourcePatternId))
    , m_patternSnapshot(std::move(patternSnapshot))
    , m_progress(progress)
    , m_createdAt(createdAt)
    , m_updatedAt(updatedAt)
    , m_stepStates(std::move(stepStates))
    , m_status(status)
{
}

const QString &ActiveProject::id() const noexcept
{
    return m_id;
}

const QString &ActiveProject::sourcePatternId() const noexcept
{
    return m_sourcePatternId;
}

const PatternSnapshot &ActiveProject::patternSnapshot() const noexcept
{
    return m_patternSnapshot;
}

const ProjectProgress &ActiveProject::progress() const noexcept
{
    return m_progress;
}

qint64 ActiveProject::createdAt() const noexcept
{
    return m_createdAt;
}

qint64 ActiveProject::updatedAt() const noexcept
{
    return m_updatedAt;
}

const QList<StepExecutionState>& ActiveProject::stepStates() const noexcept
{
    return m_stepStates;
}

ProjectStatus ActiveProject::status() const noexcept
{
    return m_status;
}

void ActiveProject::updateProgress(const ProjectProgress &progress, qint64 updatedAt) noexcept
{
    m_progress = progress;
    m_updatedAt = updatedAt;
}

void ActiveProject::updateExecution(ProjectProgress progress,
                                    QList<StepExecutionState> stepStates,
                                    qint64 updatedAt) noexcept
{
    m_progress = progress;
    m_stepStates = std::move(stepStates);
    m_updatedAt = updatedAt;
}

} // namespace gz::domain
