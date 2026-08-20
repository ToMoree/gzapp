#pragma once

#include "application/patternservice.h"
#include "presentation/model/projectexecutionmodel.h"

#include <QList>
#include <QString>
#include <QtTypes>
#include <QUrl>

namespace gz::application {
class CompletionHistoryService;
class PatternImageService;
}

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

struct ProjectSummaryItem
{
    QString projectId;
    QString patternId;
    QString patternName;
    QString currentInstruction;
    int progressPercent = 0;
    domain::ProjectStatus status = domain::ProjectStatus::Paused;
    qint64 updatedAt = 0;
    QUrl coverUrl;

    bool operator==(const ProjectSummaryItem &) const = default;
};

struct PatternSummaryItem
{
    QString patternId;
    QString name;
    domain::PatternStatus status = domain::PatternStatus::Draft;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
    bool canStart = false;
    QString hookSize;
    QString yarnName;
    QStringList yarnColors;
    QString notes;
    QUrl coverUrl;
    QString stitchText;
    bool inProgress = false;
    int completionCount = 0;

    bool operator==(const PatternSummaryItem &) const = default;
};

class HomeModel
{
public:
    HomeModel(application::PatternService &patternService,
              ProjectExecutionModel &projectModel,
              application::PatternImageService *imageService = nullptr,
              application::CompletionHistoryService *historyService = nullptr);

    [[nodiscard]] HomeRoute route() const noexcept;
    [[nodiscard]] const QList<PatternSummaryItem> &patterns() const noexcept;
    [[nodiscard]] const QList<ProjectSummaryItem> &projects() const noexcept;
    [[nodiscard]] const ProjectSummaryItem *activeProject() const noexcept;
    [[nodiscard]] bool patternHasProject(const QString &patternId) const noexcept;
    [[nodiscard]] bool hasActiveProject() const noexcept;

    [[nodiscard]] HomeModelResult load();
    [[nodiscard]] HomeModelResult startProject(const QString &patternId);
    [[nodiscard]] HomeModelResult continueProject(const QString &projectId);
    [[nodiscard]] HomeModelResult continuePattern(const QString &patternId);
    [[nodiscard]] HomeModelResult removePattern(const QString &patternId);
    [[nodiscard]] HomeModelResult showHome() noexcept;
    [[nodiscard]] HomeModelResult showActiveProject();

private:
    application::PatternService &m_patternService;
    ProjectExecutionModel &m_projectModel;
    application::PatternImageService *m_imageService = nullptr;
    application::CompletionHistoryService *m_historyService = nullptr;
    HomeRoute m_route = HomeRoute::Home;
    QList<PatternSummaryItem> m_patterns;
    QList<ProjectSummaryItem> m_projects;
};

} // namespace gz::presentation
