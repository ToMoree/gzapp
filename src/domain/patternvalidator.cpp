#include "domain/patternvalidator.h"

namespace gz::domain {
namespace {

QString roundPath(qsizetype roundIndex)
{
    return QStringLiteral("rounds[%1]").arg(roundIndex);
}

QString stepPath(qsizetype roundIndex, qsizetype stepIndex)
{
    return QStringLiteral("rounds[%1].steps[%2]").arg(roundIndex).arg(stepIndex);
}

void validateRepeatTotals(const QList<Round> &rounds, ValidationResult &result)
{
    for (qsizetype roundIndex = 0; roundIndex < rounds.size(); ++roundIndex) {
        const Round &round = rounds.at(roundIndex);
        for (qsizetype stepIndex = 0; stepIndex < round.steps.size(); ++stepIndex) {
            if (round.steps.at(stepIndex).repeatTotal < 1) {
                result.add(ValidationErrorCode::StepRepeatTotalInvalid,
                           stepPath(roundIndex, stepIndex) + QStringLiteral(".repeatTotal"));
            }
        }
    }
}

bool hasInstruction(const QList<Round> &rounds)
{
    for (const Round &round : rounds) {
        for (const Step &step : round.steps) {
            if (!step.instruction.trimmed().isEmpty())
                return true;
        }
    }
    return false;
}

void validateExecutableRounds(const QList<Round> &rounds, ValidationResult &result)
{
    for (qsizetype roundIndex = 0; roundIndex < rounds.size(); ++roundIndex) {
        const Round &round = rounds.at(roundIndex);
        if (round.steps.isEmpty()) {
            result.add(ValidationErrorCode::RoundHasNoSteps,
                       roundPath(roundIndex) + QStringLiteral(".steps"));
            continue;
        }

        for (qsizetype stepIndex = 0; stepIndex < round.steps.size(); ++stepIndex) {
            const Step &step = round.steps.at(stepIndex);
            const QString path = stepPath(roundIndex, stepIndex);
            if (step.instruction.trimmed().isEmpty())
                result.add(ValidationErrorCode::StepInstructionEmpty,
                           path + QStringLiteral(".instruction"));
        }
    }
}

void validateImageCards(const QList<ImageCard> &imageCards, ValidationResult &result)
{
    for (qsizetype index = 0; index < imageCards.size(); ++index) {
        if (imageCards.at(index).localAssetKey.trimmed().isEmpty()) {
            result.add(ValidationErrorCode::ImageAssetKeyEmpty,
                       QStringLiteral("imageCards[%1].localAssetKey").arg(index));
        }
    }
}

} // namespace

ValidationResult PatternValidator::validateForSave(const Pattern &pattern)
{
    ValidationResult result;
    if (pattern.name.trimmed().isEmpty())
        result.add(ValidationErrorCode::PatternNameEmpty, QStringLiteral("name"));
    if (pattern.rounds.isEmpty())
        result.add(ValidationErrorCode::PatternHasNoRounds, QStringLiteral("rounds"));
    if (!hasInstruction(pattern.rounds)) {
        result.add(ValidationErrorCode::PatternHasNoInstruction,
                   QStringLiteral("rounds.steps.instruction"));
    }
    validateRepeatTotals(pattern.rounds, result);
    validateImageCards(pattern.imageCards, result);
    return result;
}

ValidationResult PatternValidator::validateForProject(const Pattern &pattern)
{
    ValidationResult result = validateForSave(pattern);
    if (pattern.status != PatternStatus::Ready)
        result.add(ValidationErrorCode::PatternNotReady, QStringLiteral("status"));
    validateExecutableRounds(pattern.rounds, result);
    return result;
}

ValidationResult PatternValidator::validateSnapshot(const PatternSnapshot &snapshot)
{
    ValidationResult result;
    if (snapshot.schemaVersion != PatternSnapshot::kCurrentSchemaVersion) {
        result.add(ValidationErrorCode::SnapshotSchemaVersionUnsupported,
                   QStringLiteral("schemaVersion"));
    }
    if (snapshot.name.trimmed().isEmpty())
        result.add(ValidationErrorCode::PatternNameEmpty, QStringLiteral("pattern.name"));
    if (snapshot.rounds.isEmpty())
        result.add(ValidationErrorCode::PatternHasNoRounds, QStringLiteral("rounds"));
    validateExecutableRounds(snapshot.rounds, result);
    validateRepeatTotals(snapshot.rounds, result);
    validateImageCards(snapshot.imageCards, result);
    return result;
}

ValidationResult PatternValidator::validateProgress(const PatternSnapshot &snapshot,
                                                    const ProjectProgress &progress)
{
    ValidationResult result = validateSnapshot(snapshot);
    if (!result.isValid())
        return result;

    if (progress.roundIndex < 0
        || static_cast<qsizetype>(progress.roundIndex) >= snapshot.rounds.size()) {
        result.add(ValidationErrorCode::ProgressRoundIndexOutOfRange,
                   QStringLiteral("currentRoundIndex"));
        return result;
    }

    const Round &round = snapshot.rounds.at(progress.roundIndex);
    if (progress.stepIndex < 0
        || static_cast<qsizetype>(progress.stepIndex) >= round.steps.size()) {
        result.add(ValidationErrorCode::ProgressStepIndexOutOfRange,
                   QStringLiteral("currentStepIndex"));
        return result;
    }

    const int repeatTotal = round.steps.at(progress.stepIndex).repeatTotal;
    if (progress.currentRepeat < 1 || progress.currentRepeat > repeatTotal) {
        result.add(ValidationErrorCode::ProgressRepeatOutOfRange,
                   QStringLiteral("currentRepeat"));
    }
    return result;
}

} // namespace gz::domain
