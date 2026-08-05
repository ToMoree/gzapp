#include "presentation/model/homemodel.h"

#include <algorithm>
#include <utility>

namespace gz::presentation {
namespace {

HomeModelResult failed(database::DatabaseError error)
{
    return {HomeModelOutcome::Failed, std::move(error)};
}

QList<PatternSummaryItem> summaries(const QList<domain::Pattern> &patterns)
{
    QList<PatternSummaryItem> items;
    items.reserve(patterns.size());
    for (const domain::Pattern &pattern : patterns) {
        items.append({pattern.id,
                      pattern.name,
                      pattern.status,
                      pattern.createdAt,
                      pattern.updatedAt,
                      pattern.status == domain::PatternStatus::Ready});
    }
    return items;
}

} // namespace

HomeModel::HomeModel(application::PatternService &patternService,
                     ProjectExecutionModel &projectModel)
    : m_patternService(patternService)
    , m_projectModel(projectModel)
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

    m_patterns = summaries(*patternsResult.value);
    m_route = m_projectModel.hasProject() ? HomeRoute::Project : HomeRoute::Home;
    return {HomeModelOutcome::Loaded, {}};
}

HomeModelResult HomeModel::startProject(const QString &patternId)
{
    const ProjectModelResult result = m_projectModel.start(patternId);
    if (!result.isSuccess()) {
        return failed(result.error);
    }
    m_route = HomeRoute::Project;
    return {HomeModelOutcome::ProjectStarted, {}};
}

HomeModelResult HomeModel::removePattern(const QString &patternId)
{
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
