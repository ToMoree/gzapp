#include "domain/validationresult.h"

#include <algorithm>
#include <utility>

namespace gz::domain {

bool ValidationResult::isValid() const noexcept
{
    return m_issues.isEmpty();
}

const QList<ValidationIssue> &ValidationResult::issues() const noexcept
{
    return m_issues;
}

bool ValidationResult::contains(ValidationErrorCode code) const noexcept
{
    return std::any_of(m_issues.cbegin(), m_issues.cend(), [code](const ValidationIssue &issue) {
        return issue.code == code;
    });
}

void ValidationResult::add(ValidationErrorCode code, QString path)
{
    m_issues.append({code, std::move(path)});
}

void ValidationResult::append(const ValidationResult &other)
{
    m_issues.append(other.issues());
}

} // namespace gz::domain
