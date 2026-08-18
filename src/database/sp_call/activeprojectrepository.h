#pragma once

#include "database/base/databaseresult.h"
#include "domain/activeproject.h"
#include "domain/projectprogress.h"

#include <QList>
#include <QString>

namespace gz::database {

class ActiveProjectRepository
{
public:
    virtual ~ActiveProjectRepository() = default;
    [[nodiscard]] virtual DatabaseWriteResult create(
        const domain::ActiveProject &project) const;
    [[nodiscard]] virtual DatabaseValueResult<domain::ActiveProject> load() const;
    [[nodiscard]] virtual DatabaseValueResult<domain::ActiveProject> load(
        const QString &projectId) const;
    [[nodiscard]] virtual DatabaseValueResult<QList<domain::ActiveProject>> loadAll() const;
    [[nodiscard]] virtual DatabaseWriteResult activate(
        const QString &projectId, qint64 updatedAt) const;
    [[nodiscard]] virtual DatabaseValueResult<bool> existsForPattern(
        const QString &patternId) const;
    [[nodiscard]] virtual DatabaseWriteResult updateProgress(
        const QString &projectId,
        const domain::ProjectProgress &progress,
        qint64 updatedAt) const;
    [[nodiscard]] virtual DatabaseWriteResult updateExecutionState(
        const domain::ActiveProject& project) const;
    [[nodiscard]] virtual DatabaseWriteResult remove(const QString &projectId) const;
};

} // namespace gz::database
