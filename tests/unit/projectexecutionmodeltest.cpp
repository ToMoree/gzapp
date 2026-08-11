#include "presentation/model/projectexecutionmodel.h"

#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/patternrepository.h"

#include <QtTest>

using gz::application::ProjectService;
using gz::database::ActiveProjectRepository;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseValueResult;
using gz::database::DatabaseWriteResult;
using gz::database::PatternRepository;
using gz::domain::ActiveProject;
using gz::domain::Pattern;
using gz::domain::PatternStatus;
using gz::domain::StepExecutionStatus;
using gz::presentation::ProjectExecutionModel;
using gz::presentation::ProjectModelOutcome;

namespace {

Pattern readyPattern()
{
    Pattern pattern;
    pattern.id = QStringLiteral("pattern-1");
    pattern.name = QStringLiteral("测试图解");
    pattern.status = PatternStatus::Ready;
    pattern.rounds = {{QStringLiteral("round-1"),
                       QStringLiteral("R1"),
                       QStringLiteral("R1"),
                       {{QStringLiteral("step-1"), QStringLiteral("第一步"), 2},
                        {QStringLiteral("step-2"), QStringLiteral("第二步"), 1},
                        {QStringLiteral("step-3"), QStringLiteral("第三步"), 1}}}};
    pattern.createdAt = 10;
    pattern.updatedAt = 10;
    return pattern;
}

class FakePatternRepository final : public PatternRepository
{
public:
    mutable std::optional<Pattern> stored = readyPattern();

    DatabaseWriteResult save(const Pattern &pattern) const override
    {
        stored = pattern;
        return DatabaseWriteResult::succeeded(1);
    }

    DatabaseValueResult<Pattern> load(const QString &patternId) const override
    {
        if (!stored.has_value() || stored->id != patternId) {
            return DatabaseValueResult<Pattern>::failed(DatabaseErrorCode::NotFound,
                                                        QStringLiteral("not found"));
        }
        return DatabaseValueResult<Pattern>::succeeded(*stored);
    }

    DatabaseValueResult<QList<Pattern>> loadAll() const override
    {
        return DatabaseValueResult<QList<Pattern>>::succeeded(
                stored.has_value() ? QList<Pattern>{*stored} : QList<Pattern>{});
    }

    DatabaseWriteResult remove(const QString &patternId) const override
    {
        if (!stored.has_value() || stored->id != patternId) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                               QStringLiteral("not found"));
        }
        stored.reset();
        return DatabaseWriteResult::succeeded(1);
    }
};

class FakeProjectRepository final : public ActiveProjectRepository
{
public:
    mutable std::optional<ActiveProject> stored;
    mutable DatabaseWriteResult nextUpdate = DatabaseWriteResult::succeeded(1);

    DatabaseWriteResult create(const ActiveProject &project) const override
    {
        if (stored.has_value()) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                               QStringLiteral("conflict"));
        }
        stored = project;
        return DatabaseWriteResult::succeeded(1);
    }

    DatabaseValueResult<ActiveProject> load() const override
    {
        if (!stored.has_value()) {
            return DatabaseValueResult<ActiveProject>::failed(DatabaseErrorCode::NotFound,
                                                              QStringLiteral("not found"));
        }
        return DatabaseValueResult<ActiveProject>::succeeded(*stored);
    }

    DatabaseWriteResult updateProgress(const QString &,
                                       const gz::domain::ProjectProgress &,
                                       qint64) const override
    {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Query,
                                           QStringLiteral("legacy API not expected"));
    }

    DatabaseWriteResult updateExecutionState(const ActiveProject &project) const override
    {
        if (nextUpdate.success) {
            stored = project;
        }
        return nextUpdate;
    }

    DatabaseWriteResult remove(const QString &projectId) const override
    {
        if (!stored.has_value() || stored->id() != projectId) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                               QStringLiteral("not found"));
        }
        stored.reset();
        return DatabaseWriteResult::succeeded(1);
    }
};

struct ModelFixture
{
    qint64 now = 100;
    FakePatternRepository patternRepository;
    FakeProjectRepository projectRepository;
    ProjectService service{patternRepository,
                           projectRepository,
                           [this] { return now; },
                           [] { return QStringLiteral("project-1"); }};
    ProjectExecutionModel model{service};
};

} // namespace

class ProjectExecutionModelTest final : public QObject
{
    Q_OBJECT

private slots:
    void loadWithoutActiveProjectPublishesEmptyState();
    void startBuildsStepItemsAndLiveElapsedTime();
    void jumpPublishesCompletedSkippedAndActiveSteps();
    void restartPublishesOnlyCompletedEarlierStepsAsRestartable();
    void failedSaveKeepsLastPersistedPosition();
    void pauseAndResumeExcludeBackgroundTime();
    void navigationOutcomesAndProjectRemovalAreExplicit();
};

void ProjectExecutionModelTest::loadWithoutActiveProjectPublishesEmptyState()
{
    ModelFixture fixture;

    const auto result = fixture.model.load();

    QVERIFY(result.isSuccess());
    QCOMPARE(result.outcome, ProjectModelOutcome::NoActiveProject);
    QVERIFY(!fixture.model.hasProject());
    QVERIFY(fixture.model.stepItems(fixture.now).isEmpty());
}

void ProjectExecutionModelTest::startBuildsStepItemsAndLiveElapsedTime()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.start(QStringLiteral("pattern-1")).isSuccess());

    const auto items = fixture.model.stepItems(150);

    QCOMPARE(items.size(), 3);
    QVERIFY(items.at(0).isCurrent);
    QCOMPARE(items.at(0).executionStatus,
             std::optional<StepExecutionStatus>(StepExecutionStatus::Active));
    QVERIFY(items.at(0).hasElapsedTime);
    QCOMPARE(items.at(0).elapsedMs, 50);
    QVERIFY(!items.at(1).executionStatus.has_value());
    QVERIFY(!items.at(1).hasElapsedTime);
    QVERIFY(items.at(1).canStart);
    QVERIFY(items.at(2).canStart);
    QVERIFY(!items.at(0).canStart);
}

void ProjectExecutionModelTest::jumpPublishesCompletedSkippedAndActiveSteps()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.start(QStringLiteral("pattern-1")).isSuccess());
    fixture.now = 175;

    const auto result = fixture.model.jumpTo(0, 2);
    const auto items = fixture.model.stepItems(200);

    QVERIFY(result.isSuccess());
    QCOMPARE(items.at(0).executionStatus,
             std::optional<StepExecutionStatus>(StepExecutionStatus::Completed));
    QCOMPARE(items.at(0).elapsedMs, 75);
    QCOMPARE(items.at(1).executionStatus,
             std::optional<StepExecutionStatus>(StepExecutionStatus::Skipped));
    QVERIFY(!items.at(1).hasElapsedTime);
    QCOMPARE(items.at(1).elapsedMs, 0);
    QVERIFY(items.at(2).isCurrent);
    QCOMPARE(items.at(2).executionStatus,
             std::optional<StepExecutionStatus>(StepExecutionStatus::Active));
    QCOMPARE(items.at(2).elapsedMs, 25);
    QVERIFY(!items.at(0).canStart);
    QVERIFY(!items.at(1).canStart);
    QVERIFY(!items.at(2).canStart);
}

void ProjectExecutionModelTest::restartPublishesOnlyCompletedEarlierStepsAsRestartable()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.start(QStringLiteral("pattern-1")).isSuccess());
    fixture.now = 175;
    QVERIFY(fixture.model.jumpTo(0, 2).isSuccess());
    auto items = fixture.model.stepItems(200);
    QVERIFY(items.at(0).canRestart);
    QVERIFY(!items.at(1).canRestart);

    fixture.now = 225;
    QVERIFY(fixture.model.restartFrom(0, 0).isSuccess());
    items = fixture.model.stepItems(250);
    QVERIFY(items.at(0).isCurrent);
    QCOMPARE(items.at(0).elapsedMs, 25);
    QVERIFY(!items.at(1).executionStatus.has_value());
    QVERIFY(!items.at(2).executionStatus.has_value());
}

void ProjectExecutionModelTest::failedSaveKeepsLastPersistedPosition()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.start(QStringLiteral("pattern-1")).isSuccess());
    fixture.projectRepository.nextUpdate = DatabaseWriteResult::failed(
            DatabaseErrorCode::Query, QStringLiteral("write failed"));
    fixture.now = 150;

    const auto result = fixture.model.moveNext();

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error.code, DatabaseErrorCode::Query);
    QVERIFY(fixture.model.hasProject());
    QCOMPARE(fixture.model.project()->progress().currentRepeat, 1);
    QCOMPARE(fixture.projectRepository.stored->progress().currentRepeat, 1);
}

void ProjectExecutionModelTest::pauseAndResumeExcludeBackgroundTime()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.start(QStringLiteral("pattern-1")).isSuccess());
    fixture.now = 160;
    QVERIFY(fixture.model.pauseTiming().isSuccess());

    QCOMPARE(fixture.model.stepItems(1'000).at(0).elapsedMs, 60);

    fixture.now = 1'000;
    QVERIFY(fixture.model.resumeTiming().isSuccess());
    QCOMPARE(fixture.model.stepItems(1'025).at(0).elapsedMs, 85);
}

void ProjectExecutionModelTest::navigationOutcomesAndProjectRemovalAreExplicit()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.start(QStringLiteral("pattern-1")).isSuccess());

    const auto beginning = fixture.model.movePrevious();
    QVERIFY(beginning.isSuccess());
    QCOMPARE(beginning.outcome, ProjectModelOutcome::AtBeginning);

    QVERIFY(fixture.model.moveNext().isSuccess());
    QVERIFY(fixture.model.moveNext().isSuccess());
    QVERIFY(fixture.model.moveNext().isSuccess());
    const auto completion = fixture.model.moveNext();
    QVERIFY(completion.isSuccess());
    QCOMPARE(completion.outcome, ProjectModelOutcome::CompletionRequired);
    QVERIFY(fixture.model.hasProject());

    const auto finished = fixture.model.finish();
    QVERIFY(finished.isSuccess());
    QCOMPARE(finished.outcome, ProjectModelOutcome::Finished);
    QVERIFY(!fixture.model.hasProject());

    ModelFixture abandonedFixture;
    QVERIFY(abandonedFixture.model.start(QStringLiteral("pattern-1")).isSuccess());
    const auto abandoned = abandonedFixture.model.abandon();
    QVERIFY(abandoned.isSuccess());
    QCOMPARE(abandoned.outcome, ProjectModelOutcome::Abandoned);
    QVERIFY(!abandonedFixture.model.hasProject());
}

QTEST_GUILESS_MAIN(ProjectExecutionModelTest)

#include "projectexecutionmodeltest.moc"
