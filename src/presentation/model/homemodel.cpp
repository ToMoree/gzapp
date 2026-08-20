#include "presentation/model/homemodel.h"

#include "application/completionhistoryservice.h"
#include "application/patternimageservice.h"

#include <algorithm>
#include <utility>

namespace gz::presentation {
namespace {

HomeModelResult failed(database::DatabaseError error)
{
    return {HomeModelOutcome::Failed, std::move(error)};
}

QString stitchText(const domain::Pattern &pattern)
{
    QStringList parts;
    for (const domain::Round &round : pattern.rounds) {
        for (const domain::Step &step : round.steps) {
            if (!step.instruction.trimmed().isEmpty()) {
                parts.append(step.instruction);
            }
        }
    }
    return parts.join(QLatin1Char('\n'));
}

QList<PatternSummaryItem> summaries(const QList<domain::Pattern> &patterns,
                                        application::PatternImageService *imageService)
{
    QList<PatternSummaryItem> items;
    items.reserve(patterns.size());
    for (const domain::Pattern &pattern : patterns) {
        items.append({pattern.id,
                      pattern.name,
                      pattern.status,
                      pattern.createdAt,
                      pattern.updatedAt,
                      pattern.status == domain::PatternStatus::Ready,
                      pattern.hookSize,
                      pattern.yarnName,
                      pattern.yarnColors,
                      pattern.notes,
                      imageService && !pattern.imageCards.isEmpty()
                              ? imageService->localUrl(pattern.imageCards.first().localAssetKey)
                              : QUrl{},
                      stitchText(pattern)});
    }
    return items;
}

QList<ProjectSummaryItem> projectSummaries(const QList<domain::ActiveProject> &projects,
                                               application::PatternImageService *imageService)
{
    QList<ProjectSummaryItem> items;
    for (const domain::ActiveProject &project : projects) {
        const domain::PatternSnapshot &snapshot = project.patternSnapshot();
        int total = 0;
        int ordinal = 0;
        for (qsizetype roundIndex = 0; roundIndex < snapshot.rounds.size(); ++roundIndex) {
            for (qsizetype stepIndex = 0; stepIndex < snapshot.rounds.at(roundIndex).steps.size(); ++stepIndex) {
                if (project.progress().roundIndex == roundIndex
                    && project.progress().stepIndex == stepIndex) ordinal = total;
                ++total;
            }
        }
        const domain::Step &step = snapshot.rounds.at(project.progress().roundIndex)
                                       .steps.at(project.progress().stepIndex);
        const double within = static_cast<double>(project.progress().currentRepeat)
                              / qMax(1, step.repeatTotal);
        const int percent = total > 0 ? qBound(1, qRound((ordinal + within) * 100.0 / total), 99) : 0;
        items.append({project.id(), project.sourcePatternId(), snapshot.name, step.instruction,
                      percent, project.status(), project.updatedAt(),
                      imageService && !snapshot.imageCards.isEmpty()
                              ? imageService->localUrl(snapshot.imageCards.first().localAssetKey)
                              : QUrl{}});
    }
    return items;
}

void updateInProgressFlags(QList<PatternSummaryItem> &patterns,
                           const QList<ProjectSummaryItem> &projects)
{
    for (PatternSummaryItem &item : patterns) {
        item.inProgress = std::any_of(
            projects.cbegin(), projects.cend(), [&item](const auto &project) {
                return project.patternId == item.patternId;
            });
    }
}

} // namespace

HomeModel::HomeModel(application::PatternService &patternService,
                     ProjectExecutionModel &projectModel,
                     application::PatternImageService *imageService,
                     application::CompletionHistoryService *historyService)
    : m_patternService(patternService)
    , m_projectModel(projectModel)
    , m_imageService(imageService)
    , m_historyService(historyService)
{
}

HomeRoute HomeModel::route() const noexcept
{
    return m_route;
}

const QList<PatternSummaryItem> &HomeModel::patterns() const noexcept
{
    return m_patterns;
}

const QList<ProjectSummaryItem> &HomeModel::projects() const noexcept
{
    return m_projects;
}

const ProjectSummaryItem *HomeModel::activeProject() const noexcept
{
    for (const ProjectSummaryItem &item : m_projects)
        if (item.status == domain::ProjectStatus::Active) return &item;
    return nullptr;
}

bool HomeModel::patternHasProject(const QString &patternId) const noexcept
{
    return std::any_of(m_projects.cbegin(), m_projects.cend(), [&patternId](const auto &item) {
        return item.patternId == patternId;
    });
}

bool HomeModel::hasActiveProject() const noexcept
{
    return m_projectModel.hasProject();
}

HomeModelResult HomeModel::load()
{
    auto patternsResult = m_patternService.loadAll();
    if (!patternsResult.isSuccess()) {
        return failed(std::move(patternsResult.error));
    }

    const ProjectModelResult projectResult = m_projectModel.load();
    if (!projectResult.isSuccess()) {
        return failed(projectResult.error);
    }

    const auto projectsResult = m_projectModel.loadAll();
    if (!projectsResult.isSuccess()) return failed(std::move(projectsResult.error));
    QList<PatternSummaryItem> patternItems = summaries(*patternsResult.value, m_imageService);
    QList<ProjectSummaryItem> projectItems =
        projectSummaries(*projectsResult.value, m_imageService);
    updateInProgressFlags(patternItems, projectItems);
    for (PatternSummaryItem &item : patternItems) {
        if (m_historyService) {
            auto historyResult = m_historyService->load(item.patternId);
            if (!historyResult.isSuccess()) {
                return failed(std::move(historyResult.error));
            }
            item.completionCount = static_cast<int>(historyResult.value->size());
        }
    }
    m_patterns = std::move(patternItems);
    m_projects = std::move(projectItems);
    m_route = HomeRoute::Home;
    return {HomeModelOutcome::Loaded, {}};
}

HomeModelResult HomeModel::startProject(const QString &patternId)
{
    const ProjectModelResult result = m_projectModel.start(patternId);
    if (!result.isSuccess()) {
        return failed(result.error);
    }
    const auto projectsResult = m_projectModel.loadAll();
    if (!projectsResult.isSuccess()) return failed(std::move(projectsResult.error));
    m_projects = projectSummaries(*projectsResult.value, m_imageService);
    updateInProgressFlags(m_patterns, m_projects);
    m_route = HomeRoute::Project;
    return {HomeModelOutcome::ProjectStarted, {}};
}

HomeModelResult HomeModel::continueProject(const QString &projectId)
{
    const ProjectModelResult result = m_projectModel.switchTo(projectId);
    if (!result.isSuccess()) return failed(result.error);
    const auto projectsResult = m_projectModel.loadAll();
    if (!projectsResult.isSuccess()) return failed(std::move(projectsResult.error));
    m_projects = projectSummaries(*projectsResult.value, m_imageService);
    m_route = HomeRoute::Project;
    return {HomeModelOutcome::RouteChanged, {}};
}

HomeModelResult HomeModel::continuePattern(const QString &patternId)
{
    const auto match = std::find_if(m_projects.cbegin(), m_projects.cend(),
                                    [&patternId](const ProjectSummaryItem &item) {
        return item.patternId == patternId;
    });
    if (match == m_projects.cend()) {
        return failed({database::DatabaseErrorCode::NotFound,
                       QStringLiteral("该图解没有未完成制作")});
    }
    return continueProject(match->projectId);
}

HomeModelResult HomeModel::removePattern(const QString &patternId)
{
    if (patternHasProject(patternId)) {
        return failed({database::DatabaseErrorCode::Conflict,
                       QStringLiteral("图解有未完成制作，需先完成或放弃")});
    }
    const database::DatabaseWriteResult result = m_patternService.remove(patternId);
    if (!result.success) {
        return failed(result.error);
    }

    m_patterns.removeIf([&patternId](const PatternSummaryItem &item) {
        return item.patternId == patternId;
    });
    return {HomeModelOutcome::PatternRemoved, {}};
}

HomeModelResult HomeModel::showHome() noexcept
{
    m_route = HomeRoute::Home;
    return {HomeModelOutcome::RouteChanged, {}};
}

HomeModelResult HomeModel::showActiveProject()
{
    if (!m_projectModel.hasProject()) {
        return failed({database::DatabaseErrorCode::NotFound,
                       QStringLiteral("没有可继续的 Active Project")});
    }
    m_route = HomeRoute::Project;
    return {HomeModelOutcome::RouteChanged, {}};
}

} // namespace gz::presentation
