#include "presentation/model/patterneditormodel.h"

#include "application/patternimageservice.h"

#include <QUuid>
#include <QSet>

#include <utility>

namespace gz::presentation {
namespace {

QString createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

PatternEditorResult failed(database::DatabaseError error,
                           domain::ValidationResult validation = {})
{
    return {PatternEditorOutcome::Failed, std::move(error), std::move(validation)};
}

} // namespace

PatternEditorModel::PatternEditorModel(application::PatternService &service,
                                       IdGenerator idGenerator,
                                       application::PatternImageService *imageService)
    : m_service(service)
    , m_imageService(imageService)
    , m_idGenerator(idGenerator ? std::move(idGenerator) : IdGenerator(createId))
{
}

bool PatternEditorModel::hasPattern() const noexcept
{
    return m_pattern.has_value();
}

bool PatternEditorModel::isDirty() const noexcept
{
    return m_isDirty;
}

const domain::Pattern *PatternEditorModel::pattern() const noexcept
{
    return m_pattern.has_value() ? &*m_pattern : nullptr;
}

domain::ValidationResult PatternEditorModel::draftValidation() const
{
    return m_pattern.has_value()
            ? m_service.validateForSave(*m_pattern) : domain::ValidationResult{};
}

QUrl PatternEditorModel::exampleImageUrl() const
{
    if (!m_pattern.has_value() || m_pattern->imageCards.isEmpty() || !m_imageService) return {};
    return m_imageService->localUrl(m_pattern->imageCards.first().localAssetKey);
}

domain::ValidationResult PatternEditorModel::readyValidation() const
{
    if (!m_pattern.has_value()) {
        return {};
    }
    domain::Pattern candidate = *m_pattern;
    candidate.status = domain::PatternStatus::Ready;
    return m_service.validateForProject(candidate);
}

PatternEditorResult PatternEditorModel::newPattern()
{
    cleanupDetachedAssets();
    m_pattern = domain::Pattern{};
    m_pattern->status = domain::PatternStatus::Draft;
    m_isDirty = false;
    return {PatternEditorOutcome::NewPattern, {}, {}};
}

PatternEditorResult PatternEditorModel::replaceWithDraft(domain::Pattern pattern)
{
    cleanupDetachedAssets();
    QSet<QString> ids;
    for (const domain::Round &round : pattern.rounds) {
        if (round.id.isEmpty() || ids.contains(round.id)) {
            return invalid(QStringLiteral("Round 标识无效或重复"));
        }
        ids.insert(round.id);
        for (const domain::Step &step : round.steps) {
            if (step.id.isEmpty() || ids.contains(step.id)) {
                return invalid(QStringLiteral("Step 标识无效或重复"));
            }
            ids.insert(step.id);
        }
    }

    pattern.id.clear();
    pattern.status = domain::PatternStatus::Draft;
    pattern.createdAt = 0;
    pattern.updatedAt = 0;
    m_pattern = std::move(pattern);
    m_isDirty = true;
    return {PatternEditorOutcome::Changed, {}, {}};
}

PatternEditorResult PatternEditorModel::load(const QString &patternId)
{
    cleanupDetachedAssets();
    auto result = m_service.load(patternId);
    if (!result.isSuccess()) {
        return failed(std::move(result.error));
    }
    m_pattern = std::move(*result.value);
    m_isDirty = false;
    return {PatternEditorOutcome::Loaded, {}, {}};
}

PatternEditorResult PatternEditorModel::setName(QString name)
{
    if (!m_pattern.has_value()) {
        return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    }
    m_pattern->name = std::move(name);
    return changed();
}

PatternEditorResult PatternEditorModel::setRawText(QString rawText)
{
    if (!m_pattern.has_value()) {
        return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    }
    m_pattern->rawText = std::move(rawText);
    return changed();
}

PatternEditorResult PatternEditorModel::setHookSize(QString hookSize)
{
    if (!m_pattern.has_value()) return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    m_pattern->hookSize = std::move(hookSize);
    return changed();
}

PatternEditorResult PatternEditorModel::setYarnName(QString yarnName)
{
    if (!m_pattern.has_value()) return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    m_pattern->yarnName = std::move(yarnName);
    return changed();
}

PatternEditorResult PatternEditorModel::setYarnColors(QStringList yarnColors)
{
    if (!m_pattern.has_value()) return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    m_pattern->yarnColors = std::move(yarnColors);
    return changed();
}

PatternEditorResult PatternEditorModel::setNotes(QString notes)
{
    if (!m_pattern.has_value()) return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    m_pattern->notes = std::move(notes);
    return changed();
}

PatternEditorResult PatternEditorModel::setExampleImage(const QUrl &sourceUrl)
{
    if (!m_pattern.has_value()) return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    if (!m_imageService) return invalid(QStringLiteral("图片服务不可用"));
    auto imported = m_imageService->importImage(sourceUrl);
    if (!imported.isSuccess()) return failed(std::move(imported.error));
    if (!m_pattern->imageCards.isEmpty()) {
        m_pendingAssetCleanup.append(m_pattern->imageCards.first().localAssetKey);
    }
    m_pattern->imageCards = {*imported.value};
    return changed();
}

PatternEditorResult PatternEditorModel::clearExampleImage()
{
    if (!m_pattern.has_value()) return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    if (!m_pattern->imageCards.isEmpty()) {
        m_pendingAssetCleanup.append(m_pattern->imageCards.first().localAssetKey);
        m_pattern->imageCards.clear();
    }
    return changed();
}

PatternEditorResult PatternEditorModel::addRound(QString label, QString sourceText)
{
    if (!m_pattern.has_value()) {
        return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    }
    const QString id = nextRoundId();
    if (id.isEmpty()) {
        return invalid(QStringLiteral("无法生成唯一 Round 标识"));
    }
    m_pattern->rounds.append({id, std::move(label), std::move(sourceText), {}});
    return changed();
}

PatternEditorResult PatternEditorModel::updateRound(int roundIndex,
                                                     QString label,
                                                     QString sourceText)
{
    if (!validRoundIndex(roundIndex)) {
        return invalid(QStringLiteral("Round 索引无效"));
    }
    domain::Round &round = m_pattern->rounds[roundIndex];
    round.label = std::move(label);
    round.sourceText = std::move(sourceText);
    return changed();
}

PatternEditorResult PatternEditorModel::moveRound(int fromIndex, int toIndex)
{
    if (!validRoundIndex(fromIndex) || !validRoundIndex(toIndex)) {
        return invalid(QStringLiteral("Round 移动索引无效"));
    }
    m_pattern->rounds.move(fromIndex, toIndex);
    return changed();
}

PatternEditorResult PatternEditorModel::removeRound(int roundIndex)
{
    if (!validRoundIndex(roundIndex)) {
        return invalid(QStringLiteral("Round 索引无效"));
    }
    m_pattern->rounds.removeAt(roundIndex);
    return changed();
}

PatternEditorResult PatternEditorModel::addStep(int roundIndex,
                                                QString instruction,
                                                int repeatTotal)
{
    if (!validRoundIndex(roundIndex)) {
        return invalid(QStringLiteral("Round 索引无效"));
    }
    if (repeatTotal < 1) {
        return invalid(QStringLiteral("Step 重复次数必须大于等于 1"));
    }
    const QString id = nextStepId();
    if (id.isEmpty()) {
        return invalid(QStringLiteral("无法生成唯一 Step 标识"));
    }
    m_pattern->rounds[roundIndex].steps.append(
            {id, std::move(instruction), repeatTotal});
    return changed();
}

PatternEditorResult PatternEditorModel::updateStep(int roundIndex,
                                                   int stepIndex,
                                                   QString instruction,
                                                   int repeatTotal)
{
    if (!validStepIndex(roundIndex, stepIndex)) {
        return invalid(QStringLiteral("Step 索引无效"));
    }
    if (repeatTotal < 1) {
        return invalid(QStringLiteral("Step 重复次数必须大于等于 1"));
    }
    domain::Step &step = m_pattern->rounds[roundIndex].steps[stepIndex];
    step.instruction = std::move(instruction);
    step.repeatTotal = repeatTotal;
    return changed();
}

PatternEditorResult PatternEditorModel::moveStep(int roundIndex,
                                                 int fromIndex,
                                                 int toIndex)
{
    if (!validStepIndex(roundIndex, fromIndex)
            || !validStepIndex(roundIndex, toIndex)) {
        return invalid(QStringLiteral("Step 移动索引无效"));
    }
    m_pattern->rounds[roundIndex].steps.move(fromIndex, toIndex);
    return changed();
}

PatternEditorResult PatternEditorModel::removeStep(int roundIndex, int stepIndex)
{
    if (!validStepIndex(roundIndex, stepIndex)) {
        return invalid(QStringLiteral("Step 索引无效"));
    }
    m_pattern->rounds[roundIndex].steps.removeAt(stepIndex);
    return changed();
}

PatternEditorResult PatternEditorModel::saveDraft()
{
    return save(domain::PatternStatus::Draft);
}

PatternEditorResult PatternEditorModel::saveReady()
{
    return save(domain::PatternStatus::Ready);
}

PatternEditorResult PatternEditorModel::save(domain::PatternStatus status)
{
    if (!m_pattern.has_value()) {
        return invalid(QStringLiteral("没有正在编辑的 Pattern"));
    }

    domain::Pattern candidate = *m_pattern;
    candidate.status = status;
    domain::ValidationResult validation = status == domain::PatternStatus::Ready
            ? m_service.validateForProject(candidate)
            : m_service.validateForSave(candidate);
    if (!validation.isValid()) {
        const QString errorPath = validation.issues().first().path;
        return failed({database::DatabaseErrorCode::InvalidData,
                       errorPath},
                      std::move(validation));
    }

    auto result = m_service.save(std::move(candidate));
    if (!result.isSuccess()) {
        return failed(std::move(result.error));
    }
    m_pattern = std::move(*result.value);
    m_isDirty = false;
    cleanupDetachedAssets();
    return {PatternEditorOutcome::Saved, {}, {}};
}

PatternEditorResult PatternEditorModel::changed()
{
    m_isDirty = true;
    return {PatternEditorOutcome::Changed, {}, {}};
}

PatternEditorResult PatternEditorModel::invalid(QString message) const
{
    return failed({database::DatabaseErrorCode::InvalidData, std::move(message)});
}

QString PatternEditorModel::nextRoundId() const
{
    const QString id = m_idGenerator();
    if (id.isEmpty() || !m_pattern.has_value()) {
        return {};
    }
    for (const domain::Round &round : m_pattern->rounds) {
        if (round.id == id) {
            return {};
        }
    }
    return id;
}

QString PatternEditorModel::nextStepId() const
{
    const QString id = m_idGenerator();
    if (id.isEmpty() || !m_pattern.has_value()) {
        return {};
    }
    for (const domain::Round &round : m_pattern->rounds) {
        for (const domain::Step &step : round.steps) {
            if (step.id == id) {
                return {};
            }
        }
    }
    return id;
}

bool PatternEditorModel::validRoundIndex(int roundIndex) const noexcept
{
    return m_pattern.has_value() && roundIndex >= 0
            && static_cast<qsizetype>(roundIndex) < m_pattern->rounds.size();
}

bool PatternEditorModel::validStepIndex(int roundIndex, int stepIndex) const noexcept
{
    return validRoundIndex(roundIndex) && stepIndex >= 0
            && static_cast<qsizetype>(stepIndex)
                    < m_pattern->rounds.at(roundIndex).steps.size();
}

void PatternEditorModel::cleanupDetachedAssets()
{
    if (m_imageService && m_pattern.has_value() && m_pattern->id.isEmpty()) {
        for (const domain::ImageCard &card : std::as_const(m_pattern->imageCards))
            m_pendingAssetCleanup.append(card.localAssetKey);
    }
    if (m_imageService) {
        for (const QString &assetKey : std::as_const(m_pendingAssetCleanup)) {
            (void)m_imageService->removeIfUnreferenced(assetKey);
        }
    }
    m_pendingAssetCleanup.clear();
}

} // namespace gz::presentation
