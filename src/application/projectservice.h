#pragma once

#include "database/base/databaseresult.h"
#include "domain/activeproject.h"
#include "domain/progressnavigator.h"

#include <functional>
#include <optional>

namespace gz::database {

class ActiveProjectRepository;
class CompletionSummaryRepository;
class PatternRepository;

} // namespace gz::database

namespace gz::application {

struct ProjectTransitionResult
{
    domain::NavigationOutcome outcome = domain::NavigationOutcome::Invalid;
    std::optional<domain::ActiveProject> project;
    database::DatabaseError error;

    [[nodiscard]] bool isSuccess() const noexcept
    {
        return project.has_value() && !error.isError();
    }
};

class ProjectService
{
public:
    using Clock = std::function<qint64()>;
    using IdGenerator = std::function<QString()>;

    ProjectService(database::PatternRepository& patternRepository,
                   database::ActiveProjectRepository& projectRepository,
                   Clock clock = {},
                   IdGenerator idGenerator = {});
    ProjectService(database::PatternRepository& patternRepository,
                   database::ActiveProjectRepository& projectRepository,
                   database::CompletionSummaryRepository& completionRepository,
                   Clock clock = {},
                   IdGenerator idGenerator = {});

    [[nodiscard]] database::DatabaseValueResult<domain::ActiveProject> start(
        const QString& patternId) const;
    [[nodiscard]] database::DatabaseValueResult<domain::ActiveProject> load() const;
    [[nodiscard]] database::DatabaseValueResult<QList<domain::ActiveProject>> loadAll() const;
    [[nodiscard]] database::DatabaseValueResult<domain::ActiveProject> switchTo(
        const QString &projectId) const;
    [[nodiscard]] ProjectTransitionResult moveNext() const;
    [[nodiscard]] ProjectTransitionResult movePrevious() const;
    [[nodiscard]] ProjectTransitionResult jumpTo(int roundIndex, int stepIndex) const;
    [[nodiscard]] ProjectTransitionResult restartFrom(int roundIndex, int stepIndex) const;
    [[nodiscard]] database::DatabaseValueResult<domain::ActiveProject> pauseTiming() const;
    [[nodiscard]] database::DatabaseValueResult<domain::ActiveProject> resumeTiming() const;
    [[nodiscard]] database::DatabaseWriteResult finish() const;
    [[nodiscard]] database::DatabaseWriteResult abandon() const;

private:
    [[nodiscard]] ProjectTransitionResult move(bool forward) const;
    [[nodiscard]] database::DatabaseValueResult<domain::ActiveProject> persist(
        domain::ActiveProject project) const;

    database::PatternRepository& m_patternRepository;
    database::ActiveProjectRepository& m_projectRepository;
    Clock m_clock;
    IdGenerator m_idGenerator;
    database::CompletionSummaryRepository *m_completionRepository = nullptr;
};

} // namespace gz::application
