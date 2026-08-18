#include "presentation/viewmodel/projectexecutionviewmodel.h"

#include <QDateTime>
#include <QSettings>

#include <algorithm>
#include <utility>

namespace gz::presentation {
namespace {

qint64 currentTime()
{
    return QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
}

bool running(const domain::ActiveProject *project)
{
    if (project == nullptr) return false;
    const domain::ProjectProgress &progress = project->progress();
    const domain::Round &round = project->patternSnapshot().rounds.at(progress.roundIndex);
    const QString &stepId = round.steps.at(progress.stepIndex).id;
    for (const domain::StepExecutionState &state : project->stepStates()) {
        if (state.stepId == stepId) return state.activeStartedAt.has_value();
    }
    return false;
}

} // namespace

ProjectExecutionViewModel::ProjectExecutionViewModel(ProjectExecutionModel &model,
                                                     Clock clock,
                                                     QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_clock(clock ? std::move(clock) : Clock(currentTime))
    , m_steps(this)
{
    m_detailedMode = QSettings().value(QStringLiteral("making/detailedMode"), false).toBool();
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout,
            this, &ProjectExecutionViewModel::refreshElapsedTime);
    refresh();
}

bool ProjectExecutionViewModel::hasProject() const noexcept
{
    return m_hasProject;
}

bool ProjectExecutionViewModel::isBusy() const noexcept
{
    return m_busy;
}

QString ProjectExecutionViewModel::projectId() const
{
    return m_projectId;
}

QString ProjectExecutionViewModel::patternName() const
{
    return m_patternName;
}
QString ProjectExecutionViewModel::hookSize() const { return m_hookSize; }
QString ProjectExecutionViewModel::yarnName() const { return m_yarnName; }
QStringList ProjectExecutionViewModel::yarnColors() const { return m_yarnColors; }
QString ProjectExecutionViewModel::notes() const { return m_notes; }
bool ProjectExecutionViewModel::detailedMode() const noexcept { return m_detailedMode; }

QString ProjectExecutionViewModel::currentRoundLabel() const
{
    return m_currentRoundLabel;
}
QString ProjectExecutionViewModel::currentInstruction() const
{
    return m_currentInstruction;
}
int ProjectExecutionViewModel::currentRepeat() const noexcept
{
    return m_currentRepeat;
}

int ProjectExecutionViewModel::repeatTotal() const noexcept
{
    return m_repeatTotal;
}
bool ProjectExecutionViewModel::canMovePrevious() const noexcept
{
    return m_canMovePrevious;
}
bool ProjectExecutionViewModel::atLastPosition() const noexcept
{
    return m_atLastPosition;
}
int ProjectExecutionViewModel::currentStepIndex() const noexcept
{
    return m_currentStepIndex;
}
int ProjectExecutionViewModel::stepCount() const noexcept
{
    return m_stepCount;
}
bool ProjectExecutionViewModel::timingRunning() const noexcept
{
    return m_timingRunning;
}
qint64 ProjectExecutionViewModel::currentElapsedMs() const noexcept
{
    return m_currentElapsedMs;
}
bool ProjectExecutionViewModel::completionRequired() const noexcept
{
    return m_completionRequired;
}
QAbstractItemModel *ProjectExecutionViewModel::steps() noexcept
{
    return &m_steps;
}

QString ProjectExecutionViewModel::errorMessage() const
{
    return m_errorMessage;
}

bool ProjectExecutionViewModel::load()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.load(), tr("加载制作进度"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::moveNext()
{
    setBusy(true);
    clearError();
    setCompletionRequired(false);
    const bool success = applyResult(m_model.moveNext(), tr("进入下一步"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::movePrevious()
{
    setBusy(true);
    clearError();
    setCompletionRequired(false);
    const bool success = applyResult(m_model.movePrevious(), tr("返回上一步"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::jumpTo(int roundIndex, int stepIndex)
{
    setBusy(true);
    clearError();
    setCompletionRequired(false);
    const bool success = applyResult(m_model.jumpTo(roundIndex, stepIndex),
                                     tr("从所选步骤开始"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::restartFrom(int roundIndex, int stepIndex)
{
    setBusy(true);
    clearError();
    setCompletionRequired(false);
    const bool success = applyResult(m_model.restartFrom(roundIndex, stepIndex),
                                     tr("重新开始所选步骤"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::pauseTiming()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.pauseTiming(), tr("暂停计时"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::resumeTiming()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.resumeTiming(), tr("恢复计时"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::finish()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.finish(), tr("完成制作"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::finishAndRestart()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.finishAndRestart(), tr("再做一个"));
    setBusy(false);
    return success;
}

bool ProjectExecutionViewModel::abandon()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.abandon(), tr("放弃制作"));
    setBusy(false);
    return success;
}

void ProjectExecutionViewModel::setDetailedMode(bool detailed)
{
    if (m_detailedMode == detailed) return;
    m_detailedMode = detailed;
    QSettings().setValue(QStringLiteral("making/detailedMode"), detailed);
    emit detailedModeChanged();
}

void ProjectExecutionViewModel::cancelCompletion()
{
    setCompletionRequired(false);
}

void ProjectExecutionViewModel::clearError()
{
    setErrorMessage({});
}

bool ProjectExecutionViewModel::applyResult(const ProjectModelResult &result,
                                            const QString &operationName)
{
    if (!result.isSuccess()) {
        const QString detail = result.error.message.trimmed();
        setErrorMessage(detail.isEmpty()
                                ? tr("%1失败。请重试。").arg(operationName)
                                : tr("%1失败：%2").arg(operationName, detail));
        return false;
    }
    if (result.outcome == ProjectModelOutcome::CompletionRequired) {
        setCompletionRequired(true);
    } else if (result.outcome == ProjectModelOutcome::Finished
               || result.outcome == ProjectModelOutcome::Abandoned
               || result.outcome == ProjectModelOutcome::NoActiveProject) {
        setCompletionRequired(false);
    }
    refresh();
    return true;
}

void ProjectExecutionViewModel::refresh()
{
    const domain::ActiveProject *project = m_model.project();
    const bool hasProject = project != nullptr;
    const QString projectId = hasProject ? project->id() : QString{};
    const QString patternName = hasProject ? project->patternSnapshot().name : QString{};
    const QString hookSize = hasProject ? project->patternSnapshot().hookSize : QString{};
    const QString yarnName = hasProject ? project->patternSnapshot().yarnName : QString{};
    const QStringList yarnColors = hasProject ? project->patternSnapshot().yarnColors : QStringList{};
    const QString notes = hasProject ? project->patternSnapshot().notes : QString{};
    const QList<ProjectStepItem> items = m_model.stepItems(m_clock());
    const auto current = std::find_if(items.cbegin(), items.cend(),
                                      [](const ProjectStepItem &item) {
                                          return item.isCurrent;
                                      });
    const QString roundLabel = current != items.cend() ? current->roundLabel : QString{};
    const QString instruction = current != items.cend() ? current->instruction : QString{};
    const int repeatTotal = current != items.cend() ? current->repeatTotal : 0;
    const int currentRepeat = hasProject ? project->progress().currentRepeat : 0;
    const bool canMovePrevious = hasProject
            && (project->progress().roundIndex != 0
                || project->progress().stepIndex != 0 || currentRepeat != 1);
    const bool timingRunning = running(project);
    const qint64 elapsed = current != items.cend() ? current->elapsedMs : 0;
    const int currentStepIndex = current != items.cend()
            ? static_cast<int>(std::distance(items.cbegin(), current)) : 0;
    const int stepCount = static_cast<int>(items.size());
    const bool atLastPosition = hasProject && current != items.cend()
            && currentStepIndex == stepCount - 1 && currentRepeat == repeatTotal;

    const bool projectChangedValue = m_hasProject != hasProject
            || m_projectId != projectId || m_patternName != patternName
            || m_hookSize != hookSize || m_yarnName != yarnName
            || m_yarnColors != yarnColors || m_notes != notes;
    const bool positionChangedValue = m_currentRoundLabel != roundLabel
            || m_currentInstruction != instruction || m_currentRepeat != currentRepeat
            || m_repeatTotal != repeatTotal || m_canMovePrevious != canMovePrevious
            || m_atLastPosition != atLastPosition
            || m_currentStepIndex != currentStepIndex || m_stepCount != stepCount;
    const bool timingChangedValue = m_timingRunning != timingRunning;
    const bool elapsedChangedValue = m_currentElapsedMs != elapsed;
    m_hasProject = hasProject;
    m_projectId = projectId;
    m_patternName = patternName;
    m_hookSize = hookSize;
    m_yarnName = yarnName;
    m_yarnColors = yarnColors;
    m_notes = notes;
    m_currentRoundLabel = roundLabel;
    m_currentInstruction = instruction;
    m_currentRepeat = currentRepeat;
    m_repeatTotal = repeatTotal;
    m_canMovePrevious = canMovePrevious;
    m_atLastPosition = atLastPosition;
    m_currentStepIndex = currentStepIndex;
    m_stepCount = stepCount;
    m_timingRunning = timingRunning;
    m_currentElapsedMs = elapsed;
    (void)m_steps.replaceItems(items);
    if (timingRunning) m_timer.start(); else m_timer.stop();
    if (projectChangedValue) emit projectChanged();
    if (positionChangedValue) emit positionChanged();
    if (timingChangedValue) emit timingRunningChanged();
    if (elapsedChangedValue) emit currentElapsedMsChanged();
}

void ProjectExecutionViewModel::refreshElapsedTime()
{
    if (!m_timingRunning) return;
    const QList<ProjectStepItem> items = m_model.stepItems(m_clock());
    const auto current = std::find_if(items.cbegin(), items.cend(),
                                      [](const ProjectStepItem &item) {
                                          return item.isCurrent;
                                      });
    const qint64 elapsed = current != items.cend() ? current->elapsedMs : 0;
    (void)m_steps.replaceItems(items);
    if (m_currentElapsedMs != elapsed) {
        m_currentElapsedMs = elapsed;
        emit currentElapsedMsChanged();
    }
}

void ProjectExecutionViewModel::setBusy(bool busy)
{
    if (m_busy == busy) return;
    m_busy = busy;
    emit busyChanged();
}

void ProjectExecutionViewModel::setCompletionRequired(bool required)
{
    if (m_completionRequired == required) return;
    m_completionRequired = required;
    emit completionRequiredChanged();
}

void ProjectExecutionViewModel::setErrorMessage(QString errorMessage)
{
    if (m_errorMessage == errorMessage) return;
    m_errorMessage = std::move(errorMessage);
    emit errorMessageChanged();
}

} // namespace gz::presentation
