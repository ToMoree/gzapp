#include "domain/progressnavigator.h"

#include <QtTest>

using gz::domain::NavigationOutcome;
using gz::domain::NavigationResult;
using gz::domain::PatternSnapshot;
using gz::domain::ProgressNavigator;
using gz::domain::ProjectProgress;
using gz::domain::ValidationErrorCode;

namespace {

PatternSnapshot snapshotWithMultiplePositions()
{
    PatternSnapshot snapshot;
    snapshot.patternId = QStringLiteral("pattern-1");
    snapshot.name = QStringLiteral("进度测试");
    snapshot.rounds = {
            {QStringLiteral("round-1"),
             QStringLiteral("R1"),
             {},
             {{QStringLiteral("step-1"), QStringLiteral("A"), 2},
              {QStringLiteral("step-2"), QStringLiteral("B"), 1}}},
            {QStringLiteral("round-2"),
             QStringLiteral("R2"),
             {},
             {{QStringLiteral("step-3"), QStringLiteral("C"), 3}}},
    };
    return snapshot;
}

QList<ProjectProgress> allPositions()
{
    return {
            {0, 0, 1},
            {0, 0, 2},
            {0, 1, 1},
            {1, 0, 1},
            {1, 0, 2},
            {1, 0, 3},
    };
}

} // namespace

class ProgressNavigatorTest : public QObject
{
    Q_OBJECT

private slots:
    void nextVisitsEveryPositionInOrder();
    void previousIsTheStrictInverseOfNext();
    void nextAtLastPositionRequestsCompletion();
    void previousAtInitialPositionDoesNotMove();
    void invalidProgressDoesNotMove();
};

void ProgressNavigatorTest::nextVisitsEveryPositionInOrder()
{
    const PatternSnapshot snapshot = snapshotWithMultiplePositions();
    const QList<ProjectProgress> positions = allPositions();
    ProjectProgress current = positions.first();

    for (qsizetype index = 1; index < positions.size(); ++index) {
        const NavigationResult result = ProgressNavigator::moveNext(snapshot, current);

        QVERIFY(result.hasMoved());
        QVERIFY(result.position == positions.at(index));
        current = result.position;
    }
}

void ProgressNavigatorTest::previousIsTheStrictInverseOfNext()
{
    const PatternSnapshot snapshot = snapshotWithMultiplePositions();
    const QList<ProjectProgress> positions = allPositions();

    for (qsizetype index = 0; index + 1 < positions.size(); ++index) {
        const NavigationResult next = ProgressNavigator::moveNext(snapshot, positions.at(index));
        const NavigationResult previous =
                ProgressNavigator::movePrevious(snapshot, next.position);

        QVERIFY(next.hasMoved());
        QVERIFY(previous.hasMoved());
        QVERIFY(previous.position == positions.at(index));
    }
}

void ProgressNavigatorTest::nextAtLastPositionRequestsCompletion()
{
    const PatternSnapshot snapshot = snapshotWithMultiplePositions();
    const ProjectProgress last = allPositions().last();

    const NavigationResult result = ProgressNavigator::moveNext(snapshot, last);

    QVERIFY(result.outcome == NavigationOutcome::CompletionRequired);
    QVERIFY(result.position == last);
}

void ProgressNavigatorTest::previousAtInitialPositionDoesNotMove()
{
    const PatternSnapshot snapshot = snapshotWithMultiplePositions();
    const ProjectProgress initial = allPositions().first();

    const NavigationResult result = ProgressNavigator::movePrevious(snapshot, initial);

    QVERIFY(result.outcome == NavigationOutcome::AtBeginning);
    QVERIFY(result.position == initial);
}

void ProgressNavigatorTest::invalidProgressDoesNotMove()
{
    const PatternSnapshot snapshot = snapshotWithMultiplePositions();
    const ProjectProgress invalid = {0, 0, 3};

    const NavigationResult result = ProgressNavigator::moveNext(snapshot, invalid);

    QVERIFY(result.outcome == NavigationOutcome::Invalid);
    QVERIFY(result.position == invalid);
    QVERIFY(result.validation.contains(ValidationErrorCode::ProgressRepeatOutOfRange));
}

QTEST_APPLESS_MAIN(ProgressNavigatorTest)

#include "progressnavigatortest.moc"
