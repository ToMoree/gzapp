#include "application/imagerecognitionservice.h"
#include "application/patternservice.h"
#include "application/projectservice.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/completionsummaryrepository.h"
#include "database/sp_call/patternrepository.h"
#include "recognition/ocrengine.h"

#include <QtTest>

#include <QImage>
#include <QTemporaryDir>

#include <algorithm>

using gz::application::PatternService;
using gz::application::ProjectService;
using gz::database::ActiveProjectRepository;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseValueResult;
using gz::database::DatabaseWriteResult;
using gz::database::CompletionSummaryRepository;
using gz::database::PatternRepository;
using gz::domain::ActiveProject;
using gz::domain::NavigationOutcome;
using gz::domain::Pattern;
using gz::domain::PatternStatus;
using gz::domain::StepExecutionStatus;
using gz::domain::StepExecutionState;

namespace {

class FakeOcrEngine final : public gz::recognition::OcrEngine
{
public:
    mutable QString receivedPath;
    mutable QSize receivedImageSize;

    bool isAvailable() const override { return true; }
    QString unavailableReason() const override { return {}; }
    gz::recognition::OcrResult recognize(const QString &imagePath) const override
    {
        receivedPath = imagePath;
        QImage image(imagePath);
        receivedImageSize = image.size();
        return {true, {QStringLiteral("R1: 6x"), QStringLiteral("fake")}, {}};
    }
};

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
    mutable DatabaseWriteResult nextWrite = DatabaseWriteResult::succeeded(1);
    mutable int saveCalls = 0;

    DatabaseWriteResult save(const Pattern& pattern) const override
    {
        ++saveCalls;
        if (nextWrite.success) {
            stored = pattern;
        }
        return nextWrite;
    }

    DatabaseValueResult<Pattern> load(const QString& patternId) const override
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

    DatabaseWriteResult remove(const QString& patternId) const override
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
    mutable DatabaseWriteResult nextCreate = DatabaseWriteResult::succeeded(1);
    mutable DatabaseWriteResult nextUpdate = DatabaseWriteResult::succeeded(1);
    mutable int updateCalls = 0;

    DatabaseWriteResult create(const ActiveProject& project) const override
    {
        if (stored.has_value()) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                               QStringLiteral("conflict"));
        }
        if (nextCreate.success) {
            stored = project;
        }
        return nextCreate;
    }

    DatabaseValueResult<ActiveProject> load() const override
    {
        if (!stored.has_value()) {
            return DatabaseValueResult<ActiveProject>::failed(DatabaseErrorCode::NotFound,
                                                              QStringLiteral("not found"));
        }
        return DatabaseValueResult<ActiveProject>::succeeded(*stored);
    }

    DatabaseWriteResult updateProgress(const QString&, const gz::domain::ProjectProgress&,
                                       qint64) const override
    {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Query,
                                           QStringLiteral("legacy API not expected"));
    }

    DatabaseWriteResult updateExecutionState(const ActiveProject& project) const override
    {
        ++updateCalls;
        if (nextUpdate.success) {
            stored = project;
        }
        return nextUpdate;
    }

    DatabaseWriteResult remove(const QString& projectId) const override
    {
        if (!stored.has_value() || stored->id() != projectId) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                               QStringLiteral("not found"));
        }
        stored.reset();
        return DatabaseWriteResult::succeeded(1);
    }
};

class FakeCompletionSummaryRepository final : public CompletionSummaryRepository
{
public:
    explicit FakeCompletionSummaryRepository(FakeProjectRepository &projects)
        : projectRepository(projects)
    {
    }

    mutable std::optional<gz::domain::CompletionSummary> stored;
    FakeProjectRepository &projectRepository;

    DatabaseWriteResult completeProject(
            const QString &projectId,
            const gz::domain::CompletionSummary &summary) const override
    {
        if (!projectRepository.stored.has_value()
                || projectRepository.stored->id() != projectId) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                               QStringLiteral("not found"));
        }
        stored = summary;
        projectRepository.stored.reset();
        return DatabaseWriteResult::succeeded(2);
    }

    DatabaseValueResult<QList<gz::domain::CompletionSummary>> loadForPattern(
            const QString &patternId) const override
    {
        QList<gz::domain::CompletionSummary> values;
        if (stored.has_value() && stored->patternId == patternId)
            values.append(*stored);
        return DatabaseValueResult<QList<gz::domain::CompletionSummary>>::succeeded(
                std::move(values));
    }
};

const gz::domain::StepExecutionState& stateFor(const ActiveProject& project,
                                                const QString& stepId)
{
    for (const auto& state : project.stepStates()) {
        if (state.stepId == stepId) {
            return state;
        }
    }
    Q_UNREACHABLE_RETURN(project.stepStates().first());
}

} // namespace

class ApplicationServiceTest final : public QObject
{
    Q_OBJECT

private slots:
    void imageRecognitionDelegatesToReplaceableEngine();
    void imageRecognitionCropsNormalizedRegion();
    void patternServiceAssignsIdentityAndTimestamps();
    void patternServiceRejectsInvalidPatternBeforeRepository();
    void projectStartCreatesImmutableSnapshotAndActiveTimer();
    void projectProgressAccumulatesOnlyForegroundTime();
    void jumpMarksUntouchedIntermediateStepsSkipped();
    void restartPreservesEarlierProgressAndResetsTargetAndLaterSteps();
    void resumeIsIdempotentAndDoesNotCountOfflineTime();
    void jumpRemainsAvailableAfterNormalProgress();
    void failedPersistenceDoesNotPublishNewPosition();
    void finishRequiresLastPositionAndAbandonRemovesProject();
    void finishWritesCompletionSummaryIncludingCurrentInterval();
};

void ApplicationServiceTest::imageRecognitionDelegatesToReplaceableEngine()
{
    FakeOcrEngine engine;
    gz::application::ImageRecognitionService service(engine);

    const auto missing = service.recognizeText({});
    QVERIFY(!missing.success);
    QVERIFY(engine.receivedPath.isEmpty());

    const auto recognized = service.recognizeText(QStringLiteral("sample.png"));
    QVERIFY(recognized.success);
    QCOMPARE(engine.receivedPath, QStringLiteral("sample.png"));
    QCOMPARE(recognized.recognized.text, QStringLiteral("R1: 6x"));
}

void ApplicationServiceTest::imageRecognitionCropsNormalizedRegion()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("source.png"));
    QImage image(200, 100, QImage::Format_RGB32);
    image.fill(Qt::white);
    QVERIFY(image.save(imagePath));

    FakeOcrEngine engine;
    gz::application::ImageRecognitionService service(engine);

    const auto recognized = service.recognizeText(imagePath, QRectF(0.25, 0.2, 0.5, 0.6));

    QVERIFY(recognized.success);
    QCOMPARE(engine.receivedImageSize, QSize(100, 60));
    QVERIFY(engine.receivedPath != imagePath);
    QVERIFY(!QFileInfo::exists(engine.receivedPath));

    const auto invalid = service.recognizeText(imagePath, QRectF(-0.1, 0, 1, 1));
    QVERIFY(!invalid.success);
}

void ApplicationServiceTest::patternServiceAssignsIdentityAndTimestamps()
{
    FakePatternRepository repository;
    repository.stored.reset();
    Pattern pattern = readyPattern();
    pattern.id.clear();
    pattern.createdAt = 0;
    pattern.updatedAt = 0;
    PatternService service(repository, [] { return 1234; },
                           [] { return QStringLiteral("generated-id"); });

    const auto result = service.save(pattern);

    QVERIFY(result.isSuccess());
    QCOMPARE(result.value->id, QStringLiteral("generated-id"));
    QCOMPARE(result.value->createdAt, 1234);
    QCOMPARE(result.value->updatedAt, 1234);
    QCOMPARE(repository.saveCalls, 1);
}

void ApplicationServiceTest::patternServiceRejectsInvalidPatternBeforeRepository()
{
    FakePatternRepository repository;
    Pattern invalid = readyPattern();
    invalid.name.clear();
    PatternService service(repository, [] { return 100; },
                           [] { return QStringLiteral("unused"); });

    const auto result = service.save(invalid);

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error.code, DatabaseErrorCode::InvalidData);
    QCOMPARE(repository.saveCalls, 0);
}

void ApplicationServiceTest::projectStartCreatesImmutableSnapshotAndActiveTimer()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    ProjectService service(patterns, projects, [] { return 100; },
                           [] { return QStringLiteral("project-1"); });

    const auto started = service.start(QStringLiteral("pattern-1"));

    QVERIFY(started.isSuccess());
    QCOMPARE(started.value->id(), QStringLiteral("project-1"));
    QCOMPARE(started.value->patternSnapshot().name, patterns.stored->name);
    QCOMPARE(started.value->progress(), (gz::domain::ProjectProgress{0, 0, 1}));
    QCOMPARE(started.value->stepStates().size(), 1);
    const auto& first = started.value->stepStates().first();
    QCOMPARE(first.stepId, QStringLiteral("step-1"));
    QCOMPARE(first.status, StepExecutionStatus::Active);
    QCOMPARE(first.activeStartedAt, std::optional<qint64>(100));
}

void ApplicationServiceTest::projectProgressAccumulatesOnlyForegroundTime()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    qint64 now = 100;
    ProjectService service(patterns, projects, [&now] { return now; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());

    now = 150;
    const auto repeatMoved = service.moveNext();
    QVERIFY(repeatMoved.isSuccess());
    QCOMPARE(repeatMoved.project->progress().currentRepeat, 2);
    QCOMPARE(stateFor(*repeatMoved.project, QStringLiteral("step-1")).activeStartedAt,
             std::optional<qint64>(100));

    now = 200;
    const auto stepMoved = service.moveNext();
    QVERIFY(stepMoved.isSuccess());
    QCOMPARE(stateFor(*stepMoved.project, QStringLiteral("step-1")).accumulatedElapsedMs, 100);
    QCOMPARE(stateFor(*stepMoved.project, QStringLiteral("step-1")).status,
             StepExecutionStatus::Completed);

    now = 260;
    const auto paused = service.pauseTiming();
    QVERIFY(paused.isSuccess());
    QCOMPARE(stateFor(*paused.value, QStringLiteral("step-2")).accumulatedElapsedMs, 60);
    QVERIFY(!stateFor(*paused.value, QStringLiteral("step-2")).activeStartedAt.has_value());

    now = 1000;
    const auto resumed = service.resumeTiming();
    QVERIFY(resumed.isSuccess());
    QCOMPARE(stateFor(*resumed.value, QStringLiteral("step-2")).activeStartedAt,
             std::optional<qint64>(1000));

    now = 1020;
    const auto nextStep = service.moveNext();
    QVERIFY(nextStep.isSuccess());
    QCOMPARE(stateFor(*nextStep.project, QStringLiteral("step-2")).accumulatedElapsedMs, 80);
}

void ApplicationServiceTest::jumpMarksUntouchedIntermediateStepsSkipped()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    qint64 now = 100;
    ProjectService service(patterns, projects, [&now] { return now; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());

    now = 175;
    const auto jumped = service.jumpTo(0, 2);

    QVERIFY(jumped.isSuccess());
    QCOMPARE(jumped.project->progress(), (gz::domain::ProjectProgress{0, 2, 1}));
    QCOMPARE(stateFor(*jumped.project, QStringLiteral("step-1")).accumulatedElapsedMs, 75);
    const auto& skipped = stateFor(*jumped.project, QStringLiteral("step-2"));
    QCOMPARE(skipped.status, StepExecutionStatus::Skipped);
    QVERIFY(!skipped.hasStarted);
    QCOMPARE(skipped.accumulatedElapsedMs, 0);
    QVERIFY(!skipped.activeStartedAt.has_value());
    QCOMPARE(stateFor(*jumped.project, QStringLiteral("step-3")).status,
             StepExecutionStatus::Active);
}

void ApplicationServiceTest::restartPreservesEarlierProgressAndResetsTargetAndLaterSteps()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    qint64 now = 100;
    ProjectService service(patterns, projects, [&now] { return now; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());
    now = 150;
    QVERIFY(service.moveNext().isSuccess());
    now = 200;
    QVERIFY(service.moveNext().isSuccess());
    now = 250;
    QVERIFY(service.moveNext().isSuccess());
    now = 300;
    QVERIFY(service.moveNext().isSuccess());

    now = 350;
    const auto restarted = service.restartFrom(0, 1);

    QVERIFY(restarted.isSuccess());
    QCOMPARE(restarted.project->progress(), (gz::domain::ProjectProgress{0, 1, 1}));
    QCOMPARE(stateFor(*restarted.project, QStringLiteral("step-1")).accumulatedElapsedMs, 100);
    const auto &target = stateFor(*restarted.project, QStringLiteral("step-2"));
    QCOMPARE(target.status, StepExecutionStatus::Active);
    QCOMPARE(target.accumulatedElapsedMs, 0);
    QCOMPARE(target.activeStartedAt, std::optional<qint64>(350));
    QVERIFY(std::none_of(restarted.project->stepStates().cbegin(),
                         restarted.project->stepStates().cend(),
                         [](const StepExecutionState &state) {
                             return state.stepId == QStringLiteral("step-3");
                         }));
}

void ApplicationServiceTest::resumeIsIdempotentAndDoesNotCountOfflineTime()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    qint64 now = 100;
    ProjectService service(patterns, projects, [&now] { return now; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());

    now = 1'000;
    const auto resumed = service.resumeTiming();

    QVERIFY(resumed.isSuccess());
    const auto &active = stateFor(*resumed.value, QStringLiteral("step-1"));
    QCOMPARE(active.accumulatedElapsedMs, 0);
    QCOMPARE(active.activeStartedAt, std::optional<qint64>(1'000));
}

void ApplicationServiceTest::jumpRemainsAvailableAfterNormalProgress()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    qint64 now = 100;
    ProjectService service(patterns, projects, [&now] { return now; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());

    now = 125;
    QVERIFY(service.moveNext().isSuccess());
    now = 150;
    QVERIFY(service.moveNext().isSuccess());
    QCOMPARE(projects.stored->progress(), (gz::domain::ProjectProgress{0, 1, 1}));

    now = 175;
    const auto jumped = service.jumpTo(0, 2);

    QVERIFY(jumped.isSuccess());
    QCOMPARE(jumped.project->progress(), (gz::domain::ProjectProgress{0, 2, 1}));
    QCOMPARE(stateFor(*jumped.project, QStringLiteral("step-2")).status,
             StepExecutionStatus::Completed);
    QCOMPARE(stateFor(*jumped.project, QStringLiteral("step-3")).status,
             StepExecutionStatus::Active);
}

void ApplicationServiceTest::failedPersistenceDoesNotPublishNewPosition()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    qint64 now = 100;
    ProjectService service(patterns, projects, [&now] { return now; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());
    projects.nextUpdate = DatabaseWriteResult::failed(DatabaseErrorCode::Query,
                                                      QStringLiteral("disk full"));

    now = 150;
    const auto moved = service.moveNext();

    QVERIFY(!moved.isSuccess());
    QCOMPARE(moved.error.code, DatabaseErrorCode::Query);
    QCOMPARE(projects.stored->progress(), (gz::domain::ProjectProgress{0, 0, 1}));
}

void ApplicationServiceTest::finishRequiresLastPositionAndAbandonRemovesProject()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    ProjectService service(patterns, projects, [] { return 100; },
                           [] { return QStringLiteral("project-1"); });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());

    const auto premature = service.finish();
    QVERIFY(!premature.success);
    QCOMPARE(premature.error.code, DatabaseErrorCode::InvalidData);
    QVERIFY(projects.stored.has_value());

    const auto abandoned = service.abandon();
    QVERIFY(abandoned.success);
    QVERIFY(!projects.stored.has_value());
}

void ApplicationServiceTest::finishWritesCompletionSummaryIncludingCurrentInterval()
{
    FakePatternRepository patterns;
    FakeProjectRepository projects;
    FakeCompletionSummaryRepository summaries(projects);
    qint64 now = 100;
    int idIndex = 0;
    ProjectService service(patterns, projects, summaries, [&now] { return now; },
                           [&idIndex] {
        return idIndex++ == 0 ? QStringLiteral("project-1")
                              : QStringLiteral("summary-1");
    });
    QVERIFY(service.start(QStringLiteral("pattern-1")).isSuccess());
    now = 150;
    QVERIFY(service.moveNext().isSuccess());
    now = 200;
    QVERIFY(service.moveNext().isSuccess());
    now = 240;
    QVERIFY(service.moveNext().isSuccess());

    now = 300;
    const auto finished = service.finish();

    QVERIFY(finished.success);
    QVERIFY(!projects.stored.has_value());
    QVERIFY(summaries.stored.has_value());
    QCOMPARE(summaries.stored->id, QStringLiteral("summary-1"));
    QCOMPARE(summaries.stored->patternId, QStringLiteral("pattern-1"));
    QCOMPARE(summaries.stored->completedAt, 300);
    QCOMPARE(summaries.stored->totalElapsedMs, 200);
}

QTEST_APPLESS_MAIN(ApplicationServiceTest)

#include "applicationservicetest.moc"
