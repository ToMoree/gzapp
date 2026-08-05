#pragma once

#include "application/patternservice.h"
#include "presentation/model/projectexecutionmodel.h"

#include <QList>
#include <QString>
#include <QtTypes>

namespace gz::presentation {

enum class HomeRoute
{
    Home,
    Project,
};

enum class HomeModelOutcome
{
    Loaded,
    ProjectStarted,
    PatternRemoved,
    RouteChanged,
    Failed,
};

struct HomeModelResult
{
    HomeModelOutcome outcome = HomeModelOutcome::Failed;
    database::DatabaseError error;

    [[nodiscard]] bool isSuccess() const noexcept
    {
        return outcome != HomeModelOutcome::Failed && !error.isError();
    }
};

struct PatternSummaryItem
{
    QString patternId;
    QString name;
    domain::PatternStatus status = domain::PatternStatus::Draft;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
    bool canStart = false;

    bool operator==(const PatternSummaryItem &) const = default;
};

class HomeModel
{
public:
    HomeModel(application::PatternService &patternService,
              ProjectExecutionModel &projectModel);

    [[nodiscard]] HomeRoute route() const noexcept;
    [[nodiscard]] const QList<PatternSummaryItem> &patterns() const noexcept;
    [[nodiscard]] bool hasActiveProject() const noexcept;

    [[nodiscard]] HomeModelResult load();
    [[nodiscard]] HomeModelResult startProject(const QString &patternId);
    [[nodiscard]] HomeModelResult removePattern(const QString &patternId);
    [[nodiscard]] HomeModelResult showHome() noexcept;
    [[nodiscard]] HomeModelResult showActiveProject();

private:
    application::PatternService &m_patternService;
    ProjectExecutionModel &m_projectModel;
    HomeRoute m_route = HomeRoute::Home;
    QList<PatternSummaryItem> m_patterns;
};

} // namespace gz::presentation
