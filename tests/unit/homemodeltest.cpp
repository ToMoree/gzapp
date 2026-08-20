#include "presentation/model/homemodel.h"

#include "application/completionhistoryservice.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/completionsummaryrepository.h"
#include "database/sp_call/patternrepository.h"

#include <QtTest>

#include <optional>
#include <utility>

using gz::application::PatternService;
using gz::application::ProjectService;
using gz::application::CompletionHistoryService;
using gz::database::ActiveProjectRepository;
using gz::database::CompletionSummaryRepository;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseValueResult;
using gz::database::DatabaseWriteResult;
using gz::database::PatternRepository;
using gz::domain::ActiveProject;
using gz::domain::Pattern;
using gz::domain::PatternStatus;
using gz::presentation::HomeModel;
using gz::presentation::HomeModelOutcome;
using gz::presentation::HomeRoute;
using gz::presentation::ProjectExecutionModel;

namespace {

Pattern pattern(QString id, PatternStatus status)
{
    Pattern value;
    value.id = std::move(id);
    value.name = status == PatternStatus::Ready
            ? QStringLiteral("可开始图解") : QStringLiteral("草稿图解");
    value.status = status;
    value.rounds = {{QStringLiteral("round-1"),
                     QStringLiteral("R1"),
                     QStringLiteral("R1"),
                     {{QStringLiteral("step-1"), QStringLiteral("第一步"), 1}}}};
    value.createdAt = 10;
    value.updatedAt = 20;
    return value;
}

class FakePatternRepository final : public PatternRepository
{
public:
    mutable QList<Pattern> stored = {
        pattern(QStringLiteral("ready-pattern"), PatternStatus::Ready),
        pattern(QStringLiteral("draft-pattern"), PatternStatus::Draft),
    };
    mutable std::optional<DatabaseErrorCode> loadAllFailure;
    mutable std::optional<DatabaseErrorCode> removeFailure;

    DatabaseWriteResult save(const Pattern &value) const override
    {
        stored.append(value);
        return DatabaseWriteResult::succeeded(1);
    }

    DatabaseValueResult<Pattern> load(const QString &patternId) const override
    {
        for (const Pattern &value : stored) {
            if (value.id == patternId) {
                return DatabaseValueResult<Pattern>::succeeded(value);
            }
        }
        return DatabaseValueResult<Pattern>::failed(DatabaseErrorCode::NotFound,
                                                    QStringLiteral("not found"));
    }

    DatabaseValueResult<QList<Pattern>> loadAll() const override
    {
        if (loadAllFailure.has_value()) {
            return DatabaseValueResult<QList<Pattern>>::failed(
                    *loadAllFailure, QStringLiteral("load failed"));
        }
        return DatabaseValueResult<QList<Pattern>>::succeeded(stored);
    }

    DatabaseWriteResult remove(const QString &patternId) const override
    {
        if (removeFailure.has_value()) {
            return DatabaseWriteResult::failed(*removeFailure,
                                               QStringLiteral("remove failed"));
        }
        const qsizetype removed = stored.removeIf([&patternId](const Pattern &value) {
            return value.id == patternId;
        });
        return removed == 1
                ? DatabaseWriteResult::succeeded(1)
                : DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                              QStringLiteral("not found"));
    }
};

class FakeProjectRepository final : public ActiveProjectRepository
{
public:
    mutable std::optional<ActiveProject> stored;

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

    DatabaseValueResult<ActiveProject> load(const QString &projectId) const override
    {
        if (!stored.has_value() || stored->id() != projectId) {
            return DatabaseValueResult<ActiveProject>::failed(
                    DatabaseErrorCode::NotFound, QStringLiteral("not found"));
        }
        return DatabaseValueResult<ActiveProject>::succeeded(*stored);
    }

    DatabaseValueResult<QList<ActiveProject>> loadAll() const override
    {
        return DatabaseValueResult<QList<ActiveProject>>::succeeded(
            stored.has_value() ? QList<ActiveProject>{*stored} : QList<ActiveProject>{});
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
        stored = project;
        return DatabaseWriteResult::succeeded(1);
    }

    DatabaseWriteResult activate(const QString &projectId, qint64) const override
    {
        return stored.has_value() && stored->id() == projectId
                ? DatabaseWriteResult::succeeded(1)
                : DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                              QStringLiteral("not found"));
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

class FakeCompletionSummaryRepository final : public CompletionSummaryRepository
{
public:
    mutable QHash<QString, QList<gz::domain::CompletionSummary>> stored;

    DatabaseValueResult<QList<gz::domain::CompletionSummary>> loadForPattern(
        const QString &patternId) const override
    {
        return DatabaseValueResult<QList<gz::domain::CompletionSummary>>::succeeded(
            stored.value(patternId));
    }
};

struct ModelFixture
{
    FakePatternRepository patternRepository;
    FakeProjectRepository projectRepository;
    FakeCompletionSummaryRepository completionRepository;
    PatternService patternService{patternRepository, [] { return 100; }};
    ProjectService projectService{patternRepository,
                                  projectRepository,
                                  [] { return 100; },
                                  [] { return QStringLiteral("project-1"); }};
    CompletionHistoryService completionHistoryService{completionRepository};
    ProjectExecutionModel projectModel{projectService};
    HomeModel homeModel{patternService, projectModel, nullptr,
                        &completionHistoryService};
};

} // namespace

class HomeModelTest final : public QObject
{
    Q_OBJECT

private slots:
    void loadWithoutActiveProjectShowsPatternSummaries();
    void loadWithActiveProjectSelectsProjectRoute();
    void loadFailureKeepsPublishedState();
    void startAndLocalNavigationPreserveActiveProject();
    void invalidStartAndFailedRemoveKeepHomeState();
    void continuePatternUsesItsExistingProject();
    void loadPublishesCompletionAndInProgressStates();
};

void HomeModelTest::loadWithoutActiveProjectShowsPatternSummaries()
{
    ModelFixture fixture;

    const auto result = fixture.homeModel.load();

    QVERIFY(result.isSuccess());
    QCOMPARE(result.outcome, HomeModelOutcome::Loaded);
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Home);
    QCOMPARE(fixture.homeModel.patterns().size(), 2);
    QVERIFY(fixture.homeModel.patterns().at(0).canStart);
    QVERIFY(!fixture.homeModel.patterns().at(1).canStart);
    QVERIFY(!fixture.homeModel.hasActiveProject());
}

void HomeModelTest::loadWithActiveProjectSelectsProjectRoute()
{
    ModelFixture fixture;
    QVERIFY(fixture.projectModel.start(QStringLiteral("ready-pattern")).isSuccess());

    const auto result = fixture.homeModel.load();

    QVERIFY(result.isSuccess());
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Home);
    QVERIFY(fixture.homeModel.hasActiveProject());
    QCOMPARE(fixture.homeModel.projects().size(), 1);
}

void HomeModelTest::loadPublishesCompletionAndInProgressStates()
{
    ModelFixture fixture;
    fixture.completionRepository.stored.insert(
        QStringLiteral("ready-pattern"),
        {{QStringLiteral("summary-1"), QStringLiteral("ready-pattern"), 90, 5000}});
    QVERIFY(fixture.projectModel.start(QStringLiteral("ready-pattern")).isSuccess());

    const auto result = fixture.homeModel.load();

    QVERIFY(result.isSuccess());
    QCOMPARE(fixture.homeModel.patterns().size(), 2);
    const auto &ready = fixture.homeModel.patterns().first();
    QVERIFY(ready.inProgress);
    QCOMPARE(ready.completionCount, 1);
    QVERIFY(ready.stitchText.contains(QStringLiteral("第一步")));
    QVERIFY(!fixture.homeModel.patterns().last().inProgress);
    QCOMPARE(fixture.homeModel.patterns().last().completionCount, 0);
}

void HomeModelTest::loadFailureKeepsPublishedState()
{
    ModelFixture fixture;
    QVERIFY(fixture.homeModel.load().isSuccess());
    fixture.patternRepository.stored.clear();
    fixture.patternRepository.loadAllFailure = DatabaseErrorCode::Query;

    const auto result = fixture.homeModel.load();

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error.code, DatabaseErrorCode::Query);
    QCOMPARE(fixture.homeModel.patterns().size(), 2);
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Home);
}

void HomeModelTest::startAndLocalNavigationPreserveActiveProject()
{
    ModelFixture fixture;
    QVERIFY(fixture.homeModel.load().isSuccess());

    const auto started = fixture.homeModel.startProject(QStringLiteral("ready-pattern"));
    QVERIFY(started.isSuccess());
    QCOMPARE(started.outcome, HomeModelOutcome::ProjectStarted);
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Project);

    QVERIFY(fixture.homeModel.showHome().isSuccess());
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Home);
    QVERIFY(fixture.homeModel.hasActiveProject());

    QVERIFY(fixture.homeModel.showActiveProject().isSuccess());
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Project);
}

void HomeModelTest::invalidStartAndFailedRemoveKeepHomeState()
{
    ModelFixture fixture;
    QVERIFY(fixture.homeModel.load().isSuccess());

    const auto invalidStart = fixture.homeModel.startProject(QStringLiteral("draft-pattern"));
    QVERIFY(!invalidStart.isSuccess());
    QCOMPARE(invalidStart.error.code, DatabaseErrorCode::InvalidData);
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Home);
    QVERIFY(!fixture.homeModel.hasActiveProject());

    fixture.patternRepository.removeFailure = DatabaseErrorCode::Query;
    const auto failedRemove = fixture.homeModel.removePattern(QStringLiteral("draft-pattern"));
    QVERIFY(!failedRemove.isSuccess());
    QCOMPARE(fixture.homeModel.patterns().size(), 2);

    fixture.patternRepository.removeFailure.reset();
    const auto removed = fixture.homeModel.removePattern(QStringLiteral("draft-pattern"));
    QVERIFY(removed.isSuccess());
    QCOMPARE(removed.outcome, HomeModelOutcome::PatternRemoved);
    QCOMPARE(fixture.homeModel.patterns().size(), 1);
}

void HomeModelTest::continuePatternUsesItsExistingProject()
{
    ModelFixture fixture;
    QVERIFY(fixture.homeModel.load().isSuccess());
    QVERIFY(fixture.homeModel.startProject(QStringLiteral("ready-pattern")).isSuccess());
    QVERIFY(fixture.homeModel.showHome().isSuccess());

    const auto continued = fixture.homeModel.continuePattern(
            QStringLiteral("ready-pattern"));

    QVERIFY(continued.isSuccess());
    QCOMPARE(fixture.homeModel.route(), HomeRoute::Project);
    const auto missing = fixture.homeModel.continuePattern(
            QStringLiteral("draft-pattern"));
    QVERIFY(!missing.isSuccess());
    QCOMPARE(missing.error.code, DatabaseErrorCode::NotFound);
}

QTEST_GUILESS_MAIN(HomeModelTest)

#include "homemodeltest.moc"
