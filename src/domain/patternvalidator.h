#pragma once

#include "domain/pattern.h"
#include "domain/projectprogress.h"
#include "domain/validationresult.h"

namespace gz::domain {

class PatternValidator
{
public:
    [[nodiscard]] static ValidationResult validateForSave(const Pattern &pattern);
    [[nodiscard]] static ValidationResult validateForProject(const Pattern &pattern);
    [[nodiscard]] static ValidationResult validateSnapshot(const PatternSnapshot &snapshot);
    [[nodiscard]] static ValidationResult validateProgress(const PatternSnapshot &snapshot,
                                                           const ProjectProgress &progress);
};

} // namespace gz::domain
