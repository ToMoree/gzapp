#include "domain/activeproject.h"
#include "domain/patternvalidator.h"

#include <QtTest>

using gz::domain::ActiveProject;
using gz::domain::Pattern;
using gz::domain::PatternSnapshot;
using gz::domain::PatternStatus;
using gz::domain::PatternValidator;
using gz::domain::ValidationErrorCode;
using gz::domain::ValidationResult;

namespace {

Pattern validPattern()
{
    Pattern pattern;
    pattern.id = QStringLiteral("pattern-1");
    pattern.name = QStringLiteral("测试图解");
    pattern.status = PatternStatus::Ready;
    pattern.rounds = {
            {QStringLiteral("round-1"),
             QStringLiteral("R1"),
             QStringLiteral("R1: 6 sc"),
             {{QStringLiteral("step-1"), QStringLiteral("6 sc"), 1}}},
    };
    return pattern;
}

PatternSnapshot validSnapshot()
{
    const Pattern pattern = validPattern();
    return {PatternSnapshot::kCurrentSchemaVersion,
            pattern.id,
            pattern.name,
            pattern.rounds,
            pattern.imageCards};
}

} // namespace

class PatternValidatorTest : public QObject
{
    Q_OBJECT

private slots:
    void emptyNameCannotBeSaved();
    void nameOnlyCannotBeSaved();
    void validDraftCanBeSavedButCannotStartProject();
    void readyPatternRejectsPlaceholderRound();
    void invalidRepeatCannotBeSaved();
    void validReadyPatternCanStartProject();
    void imageCardRequiresStableAssetKey();
    void unsupportedSnapshotIsRejected();
    void snapshotRequiresPatternName();
    void progressMustStayInsideSnapshot();
    void activeProjectKeepsItsSnapshot();
};

void PatternValidatorTest::emptyNameCannotBeSaved()
{
    Pattern pattern = validPattern();
    pattern.name = QStringLiteral("   ");

    const ValidationResult result = PatternValidator::validateForSave(pattern);

    QVERIFY(!result.isValid());
    QVERIFY(result.contains(ValidationErrorCode::PatternNameEmpty));
}

void PatternValidatorTest::nameOnlyCannotBeSaved()
{
    Pattern pattern;
    pattern.name = QStringLiteral("只有名称");

    const ValidationResult result = PatternValidator::validateForSave(pattern);

    QVERIFY(result.contains(ValidationErrorCode::PatternHasNoRounds));
    QVERIFY(result.contains(ValidationErrorCode::PatternHasNoInstruction));
}

void PatternValidatorTest::validDraftCanBeSavedButCannotStartProject()
{
    Pattern pattern = validPattern();
    pattern.status = PatternStatus::Draft;

    const ValidationResult saveResult = PatternValidator::validateForSave(pattern);
    const ValidationResult projectResult = PatternValidator::validateForProject(pattern);

    QVERIFY(saveResult.isValid());
    QVERIFY(projectResult.contains(ValidationErrorCode::PatternNotReady));
}

void PatternValidatorTest::readyPatternRejectsPlaceholderRound()
{
    Pattern pattern = validPattern();
    pattern.rounds.append({QStringLiteral("round-2"), QStringLiteral("R2"), {}, {}});

    const ValidationResult saveResult = PatternValidator::validateForSave(pattern);
    const ValidationResult projectResult = PatternValidator::validateForProject(pattern);

    QVERIFY(saveResult.isValid());
    QVERIFY(projectResult.contains(ValidationErrorCode::RoundHasNoSteps));
}

void PatternValidatorTest::invalidRepeatCannotBeSaved()
{
    Pattern pattern = validPattern();
    pattern.rounds[0].steps[0].repeatTotal = 0;

    const ValidationResult result = PatternValidator::validateForSave(pattern);

    QVERIFY(result.contains(ValidationErrorCode::StepRepeatTotalInvalid));
}

void PatternValidatorTest::validReadyPatternCanStartProject()
{
    const ValidationResult result = PatternValidator::validateForProject(validPattern());

    QVERIFY(result.isValid());
}

void PatternValidatorTest::imageCardRequiresStableAssetKey()
{
    Pattern pattern = validPattern();
    pattern.imageCards.append({QStringLiteral("card-1"), QStringLiteral("  "), 100});

    const ValidationResult result = PatternValidator::validateForSave(pattern);

    QVERIFY(result.contains(ValidationErrorCode::ImageAssetKeyEmpty));
}

void PatternValidatorTest::unsupportedSnapshotIsRejected()
{
    PatternSnapshot snapshot = validSnapshot();
    snapshot.schemaVersion = PatternSnapshot::kCurrentSchemaVersion + 1;

    const ValidationResult result = PatternValidator::validateSnapshot(snapshot);

    QVERIFY(result.contains(ValidationErrorCode::SnapshotSchemaVersionUnsupported));
}

void PatternValidatorTest::snapshotRequiresPatternName()
{
    PatternSnapshot snapshot = validSnapshot();
    snapshot.name.clear();

    const ValidationResult result = PatternValidator::validateSnapshot(snapshot);

    QVERIFY(result.contains(ValidationErrorCode::PatternNameEmpty));
}

void PatternValidatorTest::progressMustStayInsideSnapshot()
{
    const PatternSnapshot snapshot = validSnapshot();

    const ValidationResult badRound =
            PatternValidator::validateProgress(snapshot, {1, 0, 1});
    const ValidationResult badStep = PatternValidator::validateProgress(snapshot, {0, 1, 1});
    const ValidationResult badRepeat =
            PatternValidator::validateProgress(snapshot, {0, 0, 2});

    QVERIFY(badRound.contains(ValidationErrorCode::ProgressRoundIndexOutOfRange));
    QVERIFY(badStep.contains(ValidationErrorCode::ProgressStepIndexOutOfRange));
    QVERIFY(badRepeat.contains(ValidationErrorCode::ProgressRepeatOutOfRange));
}

void PatternValidatorTest::activeProjectKeepsItsSnapshot()
{
    const PatternSnapshot snapshot = validSnapshot();
    ActiveProject project(QStringLiteral("project-1"),
                          snapshot.patternId,
                          snapshot,
                          {0, 0, 1},
                          100,
                          100);

    project.updateProgress({0, 0, 1}, 200);

    QVERIFY(project.patternSnapshot() == snapshot);
    QCOMPARE(project.updatedAt(), 200);
}

QTEST_APPLESS_MAIN(PatternValidatorTest)

#include "patternvalidatortest.moc"
