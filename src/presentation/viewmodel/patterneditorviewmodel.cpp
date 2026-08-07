#include "presentation/viewmodel/patterneditorviewmodel.h"

#include <utility>

namespace gz::presentation {
namespace {

QStringList issuePaths(const domain::ValidationResult &validation)
{
    QStringList paths;
    for (const domain::ValidationIssue &issue : validation.issues()) {
        paths.append(issue.path);
    }
    return paths;
}

} // namespace

PatternEditorViewModel::PatternEditorViewModel(PatternEditorModel &model,
                                               QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_rounds(this)
{
    refresh();
}

bool PatternEditorViewModel::hasPattern() const noexcept
{
    return m_hasPattern;
}

bool PatternEditorViewModel::isDirty() const noexcept
{
    return m_dirty;
}

bool PatternEditorViewModel::isBusy() const noexcept
{
    return m_busy;
}

QString PatternEditorViewModel::patternId() const
{
    return m_patternId;
}

QString PatternEditorViewModel::name() const
{
    return m_name;
}

QString PatternEditorViewModel::rawText() const
{
    return m_rawText;
}

int PatternEditorViewModel::status() const noexcept
{
    return m_status;
}

int PatternEditorViewModel::roundCount() const noexcept
{
    return m_rounds.rowCount();
}

bool PatternEditorViewModel::canSaveDraft() const noexcept
{
    return m_canSaveDraft;
}

bool PatternEditorViewModel::canSaveReady() const noexcept
{
    return m_canSaveReady;
}

QStringList PatternEditorViewModel::validationPaths() const
{
    return m_validationPaths;
}

QAbstractItemModel *PatternEditorViewModel::rounds() noexcept
{
    return &m_rounds;
}

QString PatternEditorViewModel::errorMessage() const
{
    return m_errorMessage;
}

bool PatternEditorViewModel::createNew()
{
    clearError();
    const bool success = applyResult(m_model.newPattern(), tr("新建图解"));
    if (success) clearFormatIssues();
    return success;
}

bool PatternEditorViewModel::load(const QString &patternId)
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.load(patternId), tr("加载图解"));
    if (success) clearFormatIssues();
    setBusy(false);
    return success;
}

bool PatternEditorViewModel::changeName(const QString &name)
{
    clearError();
    return applyResult(m_model.setName(name), tr("修改名称"));
}

bool PatternEditorViewModel::changeRawText(const QString &rawText)
{
    clearError();
    return applyResult(m_model.setRawText(rawText), tr("修改原文"));
}

bool PatternEditorViewModel::addRound(const QString &label, const QString &sourceText)
{
    clearError();
    return applyResult(m_model.addRound(label, sourceText), tr("新增圈"));
}

bool PatternEditorViewModel::updateRound(int roundIndex,
                                         const QString &label,
                                         const QString &sourceText)
{
    clearError();
    const bool success = applyResult(
            m_model.updateRound(roundIndex, label, sourceText), tr("修改圈"));
    if (success) clearFormatIssue(roundIndex);
    return success;
}

bool PatternEditorViewModel::moveRound(int fromIndex, int toIndex)
{
    clearError();
    return applyResult(m_model.moveRound(fromIndex, toIndex), tr("移动圈"));
}

bool PatternEditorViewModel::removeRound(int roundIndex)
{
    clearError();
    return applyResult(m_model.removeRound(roundIndex), tr("删除圈"));
}

bool PatternEditorViewModel::addStep(int roundIndex,
                                     const QString &instruction,
                                     int repeatTotal)
{
    clearError();
    return applyResult(m_model.addStep(roundIndex, instruction, repeatTotal),
                       tr("新增步骤"));
}

bool PatternEditorViewModel::updateStep(int roundIndex,
                                        int stepIndex,
                                        const QString &instruction,
                                        int repeatTotal)
{
    clearError();
    const bool success = applyResult(
            m_model.updateStep(roundIndex, stepIndex, instruction, repeatTotal),
            tr("修改步骤"));
    if (success) clearFormatIssue(roundIndex);
    return success;
}

bool PatternEditorViewModel::moveStep(int roundIndex, int fromIndex, int toIndex)
{
    clearError();
    return applyResult(m_model.moveStep(roundIndex, fromIndex, toIndex),
                       tr("移动步骤"));
}

bool PatternEditorViewModel::removeStep(int roundIndex, int stepIndex)
{
    clearError();
    return applyResult(m_model.removeStep(roundIndex, stepIndex), tr("删除步骤"));
}

bool PatternEditorViewModel::saveDraft()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.saveDraft(), tr("保存草稿"));
    setBusy(false);
    return success;
}

bool PatternEditorViewModel::saveReady()
{
    setBusy(true);
    clearError();
    const bool success = applyResult(m_model.saveReady(), tr("保存可制作图解"));
    setBusy(false);
    return success;
}

void PatternEditorViewModel::clearError()
{
    setErrorMessage({});
}

void PatternEditorViewModel::setFormatIssues(
        const QList<application::TextParseIssue> &issues)
{
    m_invalidRoundIds.clear();
    const domain::Pattern *pattern = m_model.pattern();
    if (pattern == nullptr) return;

    QSet<int> invalidRoundNumbers;
    for (const application::TextParseIssue &issue : issues) {
        if (issue.roundNumber > 0) {
            invalidRoundNumbers.insert(issue.roundNumber);
        }
    }
    for (const domain::Round &round : pattern->rounds) {
        for (int number : invalidRoundNumbers) {
            if (round.label.compare(QStringLiteral("R%1").arg(number),
                                    Qt::CaseInsensitive) == 0) {
                m_invalidRoundIds.insert(round.id);
                break;
            }
        }
    }
    (void)m_rounds.replaceRounds(pattern->rounds, m_invalidRoundIds);
}

void PatternEditorViewModel::refresh()
{
    const domain::Pattern *pattern = m_model.pattern();
    const bool hasPattern = pattern != nullptr;
    const QString patternId = hasPattern ? pattern->id : QString{};
    const QString name = hasPattern ? pattern->name : QString{};
    const QString rawText = hasPattern ? pattern->rawText : QString{};
    const int status = hasPattern ? static_cast<int>(pattern->status)
                                  : static_cast<int>(domain::PatternStatus::Draft);
    const QList<domain::Round> rounds = hasPattern ? pattern->rounds
                                                    : QList<domain::Round>{};
    const bool dirty = m_model.isDirty();
    const domain::ValidationResult draftValidation = m_model.draftValidation();
    const domain::ValidationResult readyValidation = m_model.readyValidation();
    const bool canSaveDraft = hasPattern && draftValidation.isValid();
    const bool canSaveReady = hasPattern && readyValidation.isValid();
    const QStringList paths = hasPattern ? issuePaths(draftValidation) : QStringList{};

    const bool hasPatternChangedValue = m_hasPattern != hasPattern;
    const bool dirtyChangedValue = m_dirty != dirty;
    const bool patternIdChangedValue = m_patternId != patternId;
    const bool nameChangedValue = m_name != name;
    const bool rawTextChangedValue = m_rawText != rawText;
    const bool statusChangedValue = m_status != status;
    const int oldRoundCount = roundCount();
    const bool validationChangedValue = m_canSaveDraft != canSaveDraft
            || m_canSaveReady != canSaveReady || m_validationPaths != paths;

    m_hasPattern = hasPattern;
    m_dirty = dirty;
    m_patternId = patternId;
    m_name = name;
    m_rawText = rawText;
    m_status = status;
    m_canSaveDraft = canSaveDraft;
    m_canSaveReady = canSaveReady;
    m_validationPaths = paths;
    const bool roundsChangedValue = m_rounds.replaceRounds(rounds,
                                                            m_invalidRoundIds);

    if (hasPatternChangedValue) emit hasPatternChanged();
    if (dirtyChangedValue) emit dirtyChanged();
    if (patternIdChangedValue) emit patternIdChanged();
    if (nameChangedValue) emit nameChanged();
    if (rawTextChangedValue) emit rawTextChanged();
    if (statusChangedValue) emit statusChanged();
    if (roundsChangedValue && oldRoundCount != roundCount()) emit roundCountChanged();
    if (validationChangedValue) emit validationChanged();
}

bool PatternEditorViewModel::applyResult(const PatternEditorResult &result,
                                         const QString &operationName)
{
    if (!result.isSuccess()) {
        if (!result.validation.isValid()) {
            setValidationPaths(issuePaths(result.validation));
        }
        const QString detail = result.error.message.trimmed();
        setErrorMessage(detail.isEmpty()
                                ? tr("%1失败。请重试。").arg(operationName)
                                : tr("%1失败：%2").arg(operationName, detail));
        return false;
    }
    refresh();
    return true;
}

void PatternEditorViewModel::setBusy(bool busy)
{
    if (m_busy == busy) return;
    m_busy = busy;
    emit busyChanged();
}

void PatternEditorViewModel::setErrorMessage(QString errorMessage)
{
    if (m_errorMessage == errorMessage) return;
    m_errorMessage = std::move(errorMessage);
    emit errorMessageChanged();
}

void PatternEditorViewModel::setValidationPaths(QStringList paths)
{
    if (m_validationPaths == paths) return;
    m_validationPaths = std::move(paths);
    emit validationChanged();
}

void PatternEditorViewModel::clearFormatIssue(int roundIndex)
{
    const domain::Pattern *pattern = m_model.pattern();
    if (pattern == nullptr || roundIndex < 0
            || static_cast<qsizetype>(roundIndex) >= pattern->rounds.size()) {
        return;
    }
    if (m_invalidRoundIds.remove(pattern->rounds.at(roundIndex).id)) {
        (void)m_rounds.replaceRounds(pattern->rounds, m_invalidRoundIds);
    }
}

void PatternEditorViewModel::clearFormatIssues()
{
    if (m_invalidRoundIds.isEmpty()) return;
    m_invalidRoundIds.clear();
    const domain::Pattern *pattern = m_model.pattern();
    (void)m_rounds.replaceRounds(pattern != nullptr ? pattern->rounds
                                                     : QList<domain::Round>{});
}

} // namespace gz::presentation
