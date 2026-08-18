#pragma once

#include <QString>
#include <QtTypes>

namespace gz::domain {

struct CompletionSummary
{
    QString id;
    QString patternId;
    qint64 completedAt = 0;
    qint64 totalElapsedMs = 0;

    bool operator==(const CompletionSummary &) const = default;
};

} // namespace gz::domain
