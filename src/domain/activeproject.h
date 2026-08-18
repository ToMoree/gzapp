#pragma once

#include "domain/pattern.h"
#include "domain/projectprogress.h"
#include "domain/stepexecutionstate.h"

#include <QString>
#include <QtTypes>

namespace gz::domain {

enum class ProjectStatus
{
    Active,
    Paused,
};

class ActiveProject
{
public:
    ActiveProject(QString id,
                  QString sourcePatternId,
                  PatternSnapshot patternSnapshot,
                  ProjectProgress progress,
                  qint64 createdAt,
                  qint64 updatedAt,
                  QList<StepExecutionState> stepStates = {},
                  ProjectStatus status = ProjectStatus::Active);

    [[nodiscard]] const QString &id() const noexcept;
    [[nodiscard]] const QString &sourcePatternId() const noexcept;
    [[nodiscard]] const PatternSnapshot &patternSnapshot() const noexcept;
    [[nodiscard]] const ProjectProgress &progress() const noexcept;
    [[nodiscard]] qint64 createdAt() const noexcept;
    [[nodiscard]] qint64 updatedAt() const noexcept;
    [[nodiscard]] const QList<StepExecutionState>& stepStates() const noexcept;
    [[nodiscard]] ProjectStatus status() const noexcept;

    void updateProgress(const ProjectProgress &progress, qint64 updatedAt) noexcept;
    void updateExecution(ProjectProgress progress,
                         QList<StepExecutionState> stepStates,
                         qint64 updatedAt) noexcept;

private:
    QString m_id;
    QString m_sourcePatternId;
    PatternSnapshot m_patternSnapshot;
    ProjectProgress m_progress;
    qint64 m_createdAt = 0;
    qint64 m_updatedAt = 0;
    QList<StepExecutionState> m_stepStates;
    ProjectStatus m_status = ProjectStatus::Active;
};

} // namespace gz::domain
