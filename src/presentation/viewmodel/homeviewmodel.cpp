#include "presentation/viewmodel/homeviewmodel.h"

#include <utility>

namespace gz::presentation {
namespace {

HomeViewModel::Route viewRoute(HomeRoute route)
{
    return route == HomeRoute::Project
            ? HomeViewModel::Route::Project : HomeViewModel::Route::Home;
}

} // namespace

HomeViewModel::HomeViewModel(HomeModel &model, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_patterns(this)
    , m_libraryPatterns(m_patterns, this)
    , m_projects(this)
{
}

HomeViewModel::Route HomeViewModel::route() const noexcept
{
    return m_route;
}

bool HomeViewModel::isBusy() const noexcept
{
    return m_busy;
}

bool HomeViewModel::hasActiveProject() const noexcept
{
    return m_hasActiveProject;
}

int HomeViewModel::patternCount() const noexcept
{
    return m_patterns.rowCount();
}

int HomeViewModel::projectCount() const noexcept { return m_projects.rowCount(); }

QString HomeViewModel::activeProjectName() const { return m_activeProjectName; }

QString HomeViewModel::activeInstruction() const { return m_activeInstruction; }

int HomeViewModel::activeProgressPercent() const noexcept { return m_activeProgressPercent; }
QUrl HomeViewModel::activeCoverUrl() const { return m_activeCoverUrl; }

QAbstractItemModel *HomeViewModel::projects() noexcept { return &m_projects; }

QAbstractItemModel *HomeViewModel::patterns() noexcept
{
    return &m_patterns;
}

QAbstractItemModel *HomeViewModel::libraryPatterns() noexcept
{
    return &m_libraryPatterns;
}

QString HomeViewModel::errorMessage() const
{
    return m_errorMessage;
}

bool HomeViewModel::load()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.load(), tr("加载首页"));
    setBusy(false);
    return success;
}

bool HomeViewModel::startProject(const QString &patternId)
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.startProject(patternId), tr("开始制作"));
    setBusy(false);
    return success;
}

bool HomeViewModel::continueProject(const QString &projectId)
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.continueProject(projectId), tr("继续制作"));
    setBusy(false);
    return success;
}

bool HomeViewModel::continuePattern(const QString &patternId)
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.continuePattern(patternId), tr("继续制作"));
    setBusy(false);
    return success;
}

bool HomeViewModel::patternHasProject(const QString &patternId) const
{
    return m_model.patternHasProject(patternId);
}

bool HomeViewModel::removePattern(const QString &patternId)
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.removePattern(patternId), tr("删除图解"));
    setBusy(false);
    return success;
}

bool HomeViewModel::showHome()
{
    clearError();
    return applyResult(m_model.showHome(), tr("返回首页"));
}

bool HomeViewModel::showActiveProject()
{
    clearError();
    return applyResult(m_model.showActiveProject(), tr("继续制作"));
}

void HomeViewModel::clearError()
{
    setErrorMessage({});
}

bool HomeViewModel::applyResult(const HomeModelResult &result,
                                const QString &operationName)
{
    if (!result.isSuccess()) {
        const QString detail = result.error.message.trimmed();
        setErrorMessage(detail.isEmpty()
                                ? tr("%1失败。请重试。").arg(operationName)
                                : tr("%1失败：%2").arg(operationName, detail));
        return false;
    }
    synchronize();
    return true;
}

void HomeViewModel::synchronize()
{
    const Route route = viewRoute(m_model.route());
    const bool hasActiveProject = m_model.hasActiveProject();
    const int oldPatternCount = patternCount();
    const int oldProjectCount = projectCount();
    const ProjectSummaryItem *active = m_model.activeProject();
    const QString activeName = active ? active->patternName : QString{};
    const QString activeInstruction = active ? active->currentInstruction : QString{};
    const int activeProgress = active ? active->progressPercent : 0;
    const QUrl activeCover = active ? active->coverUrl : QUrl{};

    const bool routeWasChanged = m_route != route;
    const bool activeProjectWasChanged = m_hasActiveProject != hasActiveProject;
    const bool activeSummaryChanged = m_activeProjectName != activeName
            || m_activeInstruction != activeInstruction
            || m_activeProgressPercent != activeProgress
            || m_activeCoverUrl != activeCover;
    m_route = route;
    m_hasActiveProject = hasActiveProject;
    m_activeProjectName = activeName;
    m_activeInstruction = activeInstruction;
    m_activeProgressPercent = activeProgress;
    m_activeCoverUrl = activeCover;
    const bool projectsWereChanged = m_projects.replaceItems(m_model.projects());
    const bool patternsWereChanged = m_patterns.replaceItems(m_model.patterns());

    if (routeWasChanged) {
        emit routeChanged();
    }
    if (activeProjectWasChanged) {
        emit hasActiveProjectChanged();
    }
    if (patternsWereChanged && oldPatternCount != patternCount()) {
        emit patternCountChanged();
    }
    if (projectsWereChanged || activeSummaryChanged || oldProjectCount != projectCount()) {
        emit projectsChanged();
    }
}

void HomeViewModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void HomeViewModel::setErrorMessage(QString errorMessage)
{
    if (m_errorMessage == errorMessage) {
        return;
    }
    m_errorMessage = std::move(errorMessage);
    emit errorMessageChanged();
}

} // namespace gz::presentation
