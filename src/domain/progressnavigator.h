#pragma once

#include "domain/pattern.h"
#include "domain/projectprogress.h"
#include "domain/validationresult.h"

namespace gz::domain {

enum class NavigationOutcome
{
    Moved,
    AtBeginning,
    CompletionRequired,
    Invalid,
};

struct NavigationResult
{
    NavigationOutcome outcome = NavigationOutcome::Invalid;
    ProjectProgress position;
    ValidationResult validation;

    [[nodiscard]] bool hasMoved() const noexcept
    {
        return outcome == NavigationOutcome::Moved;
    }
};

class ProgressNavigator
{
public:
    [[nodiscard]] static NavigationResult moveNext(const PatternSnapshot &snapshot,
                                                   const ProjectProgress &current);
    [[nodiscard]] static NavigationResult movePrevious(const PatternSnapshot &snapshot,
                                                       const ProjectProgress &current);
};

} // namespace gz::domain
