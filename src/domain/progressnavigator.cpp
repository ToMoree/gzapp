#include "domain/progressnavigator.h"

#include "domain/patternvalidator.h"

#include <utility>

namespace gz::domain {
namespace {

NavigationResult invalidResult(const ProjectProgress &current, ValidationResult validation)
{
    return {NavigationOutcome::Invalid, current, std::move(validation)};
}

} // namespace

NavigationResult ProgressNavigator::moveNext(const PatternSnapshot &snapshot,
                                             const ProjectProgress &current)
{
    ValidationResult validation = PatternValidator::validateProgress(snapshot, current);
    if (!validation.isValid())
        return invalidResult(current, std::move(validation));

    ProjectProgress next = current;
    const Round &round = snapshot.rounds.at(current.roundIndex);
    const Step &step = round.steps.at(current.stepIndex);

    if (current.currentRepeat < step.repeatTotal) {
        ++next.currentRepeat;
        return {NavigationOutcome::Moved, next, {}};
    }

    if (static_cast<qsizetype>(current.stepIndex + 1) < round.steps.size()) {
        ++next.stepIndex;
        next.currentRepeat = 1;
        return {NavigationOutcome::Moved, next, {}};
    }

    if (static_cast<qsizetype>(current.roundIndex + 1) < snapshot.rounds.size()) {
        ++next.roundIndex;
        next.stepIndex = 0;
        next.currentRepeat = 1;
        return {NavigationOutcome::Moved, next, {}};
    }

    return {NavigationOutcome::CompletionRequired, current, {}};
}

NavigationResult ProgressNavigator::movePrevious(const PatternSnapshot &snapshot,
                                                 const ProjectProgress &current)
{
    ValidationResult validation = PatternValidator::validateProgress(snapshot, current);
    if (!validation.isValid())
        return invalidResult(current, std::move(validation));

    ProjectProgress previous = current;
    if (current.currentRepeat > 1) {
        --previous.currentRepeat;
        return {NavigationOutcome::Moved, previous, {}};
    }

    const Round &round = snapshot.rounds.at(current.roundIndex);
    if (current.stepIndex > 0) {
        --previous.stepIndex;
        previous.currentRepeat = round.steps.at(previous.stepIndex).repeatTotal;
        return {NavigationOutcome::Moved, previous, {}};
    }

    if (current.roundIndex > 0) {
        --previous.roundIndex;
        const Round &previousRound = snapshot.rounds.at(previous.roundIndex);
        previous.stepIndex = static_cast<int>(previousRound.steps.size()) - 1;
        previous.currentRepeat = previousRound.steps.at(previous.stepIndex).repeatTotal;
        return {NavigationOutcome::Moved, previous, {}};
    }

    return {NavigationOutcome::AtBeginning, current, {}};
}

} // namespace gz::domain
