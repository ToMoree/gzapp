#pragma once

#include <QList>
#include <QString>

namespace gz::domain {

enum class ValidationErrorCode
{
    PatternNameEmpty,
    PatternHasNoRounds,
    PatternHasNoInstruction,
    PatternNotReady,
    ImageAssetKeyEmpty,
    RoundHasNoSteps,
    StepInstructionEmpty,
    StepRepeatTotalInvalid,
    SnapshotSchemaVersionUnsupported,
    ProgressRoundIndexOutOfRange,
    ProgressStepIndexOutOfRange,
    ProgressRepeatOutOfRange,
};

struct ValidationIssue
{
    ValidationErrorCode code;
    QString path;

    bool operator==(const ValidationIssue &) const = default;
};

class ValidationResult
{
public:
    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] const QList<ValidationIssue> &issues() const noexcept;
    [[nodiscard]] bool contains(ValidationErrorCode code) const noexcept;

    void add(ValidationErrorCode code, QString path = {});
    void append(const ValidationResult &other);

private:
    QList<ValidationIssue> m_issues;
};

} // namespace gz::domain
