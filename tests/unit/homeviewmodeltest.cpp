#include "presentation/viewmodel/homeviewmodel.h"

#include "application/patternservice.h"
#include "application/projectservice.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/patternrepository.h"

#include <QAbstractItemModel>
#include <QMetaObject>
#include <QSignalSpy>
#include <QtTest>

#include <optional>
#include <utility>

using gz::application::PatternService;
using gz::application::ProjectService;
using gz::database::ActiveProjectRepository;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseValueResult;
using gz::database::DatabaseWriteResult;
using gz::database::PatternRepository;
using gz::domain::ActiveProject;
using gz::domain::Pattern;
using gz::domain::PatternStatus;
using gz::presentation::HomeModel;
using gz::presentation::HomeViewModel;
using gz::presentation::PatternLibraryFilterModel;
using gz::presentation::PatternSummaryItem;
using gz::presentation::PatternSummaryListModel;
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
                                           QStringLiteral("unexpected"));
    }

    DatabaseWriteResult updateExecutionState(const ActiveProject &project) const override
    {
        stored = project;
        return DatabaseWriteResult::succeeded(1);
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

struct Fixture
{
    FakePatternRepository patternRepository;
    FakeProjectRepository projectRepository;
    PatternService patternService{patternRepository, [] { return 100; }};
    ProjectService projectService{patternRepository,
                                  projectRepository,
                                  [] { return 100; },
                                  [] { return QStringLiteral("project-1"); }};
    ProjectExecutionModel projectModel{projectService};
    HomeModel homeModel{patternService, projectModel};
    HomeViewModel viewModel{homeModel};
};

bool invokeBool(QObject *object, const char *method)
{
    bool returned = false;
    const bool invoked = QMetaObject::invokeMethod(object,
                                                   method,
                                                   Q_RETURN_ARG(bool, returned));
    return invoked && returned;
}

bool invokeBool(QObject *object, const char *method, const QString &argument)
{
    bool returned = false;
    const bool invoked = QMetaObject::invokeMethod(object,
                                                   method,
                                                   Q_RETURN_ARG(bool, returned),
                                                   Q_ARG(QString, argument));
    return invoked && returned;
}

} // namespace

class HomeViewModelTest final : public QObject
{
    Q_OBJECT

private slots:
    void initialPropertiesAreStable();
    void loadPublishesListRolesAndSignals();
    void startAndNavigationPublishRouteAndActiveProject();
    void removeUpdatesListAfterModelSuccess();
    void failureKeepsPublishedStateAndExposesError();
    void libraryFiltersSearchAndProjectStates();
};

void HomeViewModelTest::initialPropertiesAreStable()
{
    Fixture fixture;

    QCOMPARE(fixture.viewModel.property("route").value<HomeViewModel::Route>(),
             HomeViewModel::Route::Home);
    QVERIFY(!fixture.viewModel.property("busy").toBool());
    QVERIFY(!fixture.viewModel.property("hasActiveProject").toBool());
    QCOMPARE(fixture.viewModel.property("patternCount").toInt(), 0);
    QVERIFY(fixture.viewModel.property("errorMessage").toString().isEmpty());
    QVERIFY(fixture.viewModel.patterns() != nullptr);
    QVERIFY(fixture.viewModel.libraryPatterns() != nullptr);
}

void HomeViewModelTest::libraryFiltersSearchAndProjectStates()
{
    PatternSummaryListModel source;
    PatternSummaryItem ongoing;
    ongoing.patternId = QStringLiteral("ongoing");
    ongoing.name = QStringLiteral("水獭宝宝");
    ongoing.stitchText = QStringLiteral("R1 短针六次");
    ongoing.inProgress = true;

    PatternSummaryItem completed;
    completed.patternId = QStringLiteral("completed");
    completed.name = QStringLiteral("Sunflower");
    completed.stitchText = QStringLiteral("长针和锁针");
    completed.completionCount = 2;

    PatternSummaryItem repeated;
    repeated.patternId = QStringLiteral("repeated");
    repeated.name = QStringLiteral("奶油杯垫");
    repeated.stitchText = QStringLiteral("短针");
    repeated.inProgress = true;
    repeated.completionCount = 1;

    QVERIFY(source.replaceItems({ongoing, completed, repeated}));
    PatternLibraryFilterModel filter(source);

    QCOMPARE(filter.allCount(), 3);
    QCOMPARE(filter.inProgressCount(), 2);
    QCOMPARE(filter.completedCount(), 2);
    QCOMPARE(filter.rowCount(), 3);

    filter.setSearchText(QStringLiteral("sunFLOWER"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.index(0, 0).data(PatternSummaryListModel::PatternIdRole),
             QStringLiteral("completed"));

    filter.setSearchText(QStringLiteral("短针"));
    QCOMPARE(filter.rowCount(), 2);
    filter.setFilterIndex(static_cast<int>(PatternLibraryFilterModel::Filter::Completed));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.index(0, 0).data(PatternSummaryListModel::PatternIdRole),
             QStringLiteral("repeated"));

    filter.setSearchText({});
    QCOMPARE(filter.rowCount(), 2);
    filter.setFilterIndex(static_cast<int>(PatternLibraryFilterModel::Filter::InProgress));
    QCOMPARE(filter.rowCount(), 2);
    QCOMPARE(source.rowCount(), 3);
}

void HomeViewModelTest::loadPublishesListRolesAndSignals()
{
    Fixture fixture;
    QSignalSpy busySpy(&fixture.viewModel, &HomeViewModel::busyChanged);
    QSignalSpy countSpy(&fixture.viewModel, &HomeViewModel::patternCountChanged);
    QSignalSpy resetSpy(fixture.viewModel.patterns(),
                        &QAbstractItemModel::modelReset);

    QVERIFY(invokeBool(&fixture.viewModel, "load"));

    QCOMPARE(busySpy.count(), 2);
    QCOMPARE(countSpy.count(), 1);
    QCOMPARE(resetSpy.count(), 1);
    QCOMPARE(fixture.viewModel.patternCount(), 2);
    const QModelIndex ready = fixture.viewModel.patterns()->index(0, 0);
    QCOMPARE(ready.data(PatternSummaryListModel::PatternIdRole),
             QStringLiteral("ready-pattern"));
    QCOMPARE(ready.data(PatternSummaryListModel::NameRole),
             QStringLiteral("可开始图解"));
    QCOMPARE(ready.data(PatternSummaryListModel::StatusRole).toInt(),
             static_cast<int>(PatternStatus::Ready));
    QVERIFY(ready.data(PatternSummaryListModel::CanStartRole).toBool());
    QCOMPARE(ready.data(PatternSummaryListModel::CreatedAtRole).toLongLong(), 10);
}

void HomeViewModelTest::startAndNavigationPublishRouteAndActiveProject()
{
    Fixture fixture;
    QVERIFY(fixture.viewModel.load());
    QSignalSpy routeSpy(&fixture.viewModel, &HomeViewModel::routeChanged);
    QSignalSpy activeSpy(&fixture.viewModel,
                         &HomeViewModel::hasActiveProjectChanged);

    QVERIFY(invokeBool(&fixture.viewModel,
                       "startProject",
                       QStringLiteral("ready-pattern")));

    QCOMPARE(fixture.viewModel.route(), HomeViewModel::Route::Project);
    QVERIFY(fixture.viewModel.hasActiveProject());
    QCOMPARE(routeSpy.count(), 1);
    QCOMPARE(activeSpy.count(), 1);

    QVERIFY(invokeBool(&fixture.viewModel, "showHome"));
    QCOMPARE(fixture.viewModel.route(), HomeViewModel::Route::Home);
    QVERIFY(invokeBool(&fixture.viewModel, "showActiveProject"));
    QCOMPARE(fixture.viewModel.route(), HomeViewModel::Route::Project);
    QCOMPARE(routeSpy.count(), 3);
}

void HomeViewModelTest::removeUpdatesListAfterModelSuccess()
{
    Fixture fixture;
    QVERIFY(fixture.viewModel.load());
    QSignalSpy countSpy(&fixture.viewModel, &HomeViewModel::patternCountChanged);
    QSignalSpy resetSpy(fixture.viewModel.patterns(),
                        &QAbstractItemModel::modelReset);

    QVERIFY(invokeBool(&fixture.viewModel,
                       "removePattern",
                       QStringLiteral("draft-pattern")));

    QCOMPARE(fixture.viewModel.patternCount(), 1);
    QCOMPARE(countSpy.count(), 1);
    QCOMPARE(resetSpy.count(), 1);
    QCOMPARE(fixture.viewModel.patterns()
                     ->index(0, 0)
                     .data(PatternSummaryListModel::PatternIdRole),
             QStringLiteral("ready-pattern"));
}

void HomeViewModelTest::failureKeepsPublishedStateAndExposesError()
{
    Fixture fixture;
    QVERIFY(fixture.viewModel.load());
    fixture.patternRepository.stored.clear();
    fixture.patternRepository.loadAllFailure = DatabaseErrorCode::Query;
    QSignalSpy errorSpy(&fixture.viewModel, &HomeViewModel::errorMessageChanged);
    QSignalSpy resetSpy(fixture.viewModel.patterns(),
                        &QAbstractItemModel::modelReset);

    QVERIFY(!invokeBool(&fixture.viewModel, "load"));

    QCOMPARE(fixture.viewModel.patternCount(), 2);
    QCOMPARE(resetSpy.count(), 0);
    QVERIFY(fixture.viewModel.errorMessage().contains(QStringLiteral("加载首页失败")));
    QCOMPARE(errorSpy.count(), 1);

    QVERIFY(QMetaObject::invokeMethod(&fixture.viewModel, "clearError"));
    QVERIFY(fixture.viewModel.errorMessage().isEmpty());
    QCOMPARE(errorSpy.count(), 2);
}

QTEST_GUILESS_MAIN(HomeViewModelTest)

#include "homeviewmodeltest.moc"
