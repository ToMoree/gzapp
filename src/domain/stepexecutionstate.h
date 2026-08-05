#pragma once

#include <QString>
#include <QtTypes>

#include <optional>

namespace gz::domain {

enum class StepExecutionStatus
{
    Active,
    Completed,
    Skipped,
};

struct StepExecutionState
{
    QString stepId;
    StepExecutionStatus status = StepExecutionStatus::Active;
    bool hasStarted = true;
    qint64 accumulatedElapsedMs = 0;
    std::optional<qint64> activeStartedAt;

    bool operator==(const StepExecutionState&) const = default;
};

} // namespace gz::domain
