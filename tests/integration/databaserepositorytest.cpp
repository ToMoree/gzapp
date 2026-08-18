#include "application/patternimageservice.h"
#include "database/base/dbconnectionpool.h"
#include "database/migration/migrationmanager.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/completionsummaryrepository.h"
#include "database/sp_call/imageassetrepository.h"
#include "database/sp_call/patternrepository.h"
#include "domain/activeproject.h"
#include "domain/patternsnapshotjson.h"

#include <QFile>
#include <QImage>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

using gz::database::ActiveProjectRepository;
using gz::database::CompletionSummaryRepository;
using gz::database::DatabaseErrorCode;
using gz::database::ImageAssetRepository;
using gz::database::MigrationManager;
using gz::database::PatternRepository;
using gz::domain::ActiveProject;
using gz::domain::ImageAsset;
using gz::domain::Pattern;
using gz::domain::PatternSnapshot;
using gz::domain::PatternStatus;

void initializeMigrationResources();

namespace {

class ConnectionCleanup final
{
public:
    ~ConnectionCleanup()
    {
        DB_CNT_POOL->closeCurrentThreadConnections();
    }
};

void configureDatabase(const QString &path)
{
    DB_CNT_POOL->closeCurrentThreadConnections();
    DB_CNT_POOL->setConnectParameter({
            {QStringLiteral("db_type"), QStringLiteral("QSQLITE")},
            {QStringLiteral("db_name"), path},
    });
    DB_CNT_POOL->setAutocloseTimeout(60'000);
}

bool executeMigrationResource(QSqlDatabase &database, const QString &resourcePath)
{
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    const QStringList statements = QString::fromUtf8(file.readAll())
                                       .split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &statement : statements) {
        if (statement.trimmed().isEmpty())
            continue;

        QSqlQuery query(database);
        if (!query.exec(statement.trimmed()))
            return false;
    }
    return true;
}

Pattern pattern()
{
    Pattern value;
    value.id = QStringLiteral("pattern-1");
    value.name = QStringLiteral("小熊");
    value.status = PatternStatus::Ready;
    value.rawText = QStringLiteral("R1: 环起 6X");
    value.rounds = {
            {QStringLiteral("round-1"),
             QStringLiteral("R1"),
             QStringLiteral("R1: 环起 6X"),
             {{QStringLiteral("step-1"), QStringLiteral("环起 6X"), 2},
              {QStringLiteral("step-2"), QStringLiteral("加针"), 1},
              {QStringLiteral("step-3"), QStringLiteral("短针"), 1}}},
    };
    value.imageCards = {
            {QStringLiteral("card-1"), QStringLiteral("asset-1"), 100},
    };
    value.hookSize = QStringLiteral("3.5mm");
    value.yarnName = QStringLiteral("棉线");
    value.yarnColors = {QStringLiteral("#D9CBB6"), QStringLiteral("#74855B")};
    value.notes = QStringLiteral("测试备注");
    value.createdAt = 100;
    value.updatedAt = 100;
    return value;
}

PatternSnapshot snapshotFrom(const Pattern &value)
{
    return {PatternSnapshot::kCurrentSchemaVersion,
            value.id,
            value.name,
            value.rounds,
            value.imageCards,
            value.hookSize,
            value.yarnName,
            value.yarnColors,
            value.notes};
}

ImageAsset imageAsset()
{
    return {QStringLiteral("asset-1"),
            QStringLiteral("images/asset-1.png"),
            QStringLiteral("thumbnails/asset-1.png"),
            QStringLiteral("image/png"),
            128,
            16,
            16,
            100};
}

} // namespace

class DatabaseRepositoryTest : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();
    void migrationCreatesCurrentSchema();
    void versionOneProjectMigratesThroughVersionThree();
    void failedMigrationRollsBackSchema();
    void futureSchemaVersionIsRejected();
    void repositoriesPreserveProjectSnapshotAndAssetReferences();
    void creatingAndSwitchingProjectsPausesTimersAtomically();
    void completionSummaryAndProjectRemovalAreAtomic();
    void patternImageServiceCopiesAndRemovesPrivateAsset();
};

void DatabaseRepositoryTest::cleanup()
{
    DB_CNT_POOL->closeCurrentThreadConnections();
}

void DatabaseRepositoryTest::migrationCreatesCurrentSchema()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("migration.sqlite")));

    const MigrationManager manager;
    const auto migration = manager.migrate();
    QVERIFY2(migration.success, qPrintable(migration.error.message));
    const auto version = manager.currentVersion();

    QVERIFY(version.isSuccess());
    QCOMPARE(*version.value, MigrationManager::kCurrentSchemaVersion);

    QSqlDatabase database = DB_CNT_POOL->getSqlDatabase();
    const QStringList tables = database.tables();
    QVERIFY(tables.contains(QStringLiteral("patterns")));
    QVERIFY(tables.contains(QStringLiteral("projects")));
    QVERIFY(tables.contains(QStringLiteral("project_asset_refs")));
    QVERIFY(tables.contains(QStringLiteral("project_step_states")));
    QVERIFY(tables.contains(QStringLiteral("completion_summaries")));
    QVERIFY(!tables.contains(QStringLiteral("active_project")));
    const QString connectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(connectionName);
}

void DatabaseRepositoryTest::versionOneProjectMigratesThroughVersionThree()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("v1-to-v3.sqlite")));

    initializeMigrationResources();
    QSqlDatabase database = DB_CNT_POOL->getSqlDatabase();
    QVERIFY(executeMigrationResource(
        database, QStringLiteral(":/gzapp/database/migrations/001_initial.sql")));
    {
        QSqlQuery query(database);
        QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 1")));
        query.prepare(QStringLiteral(
            "INSERT INTO active_project("
            "singleton_key, id, source_pattern_id, pattern_snapshot_json, "
            "current_round_index, current_step_index, current_repeat, created_at, updated_at) "
            "VALUES(1, ?, ?, ?, 0, 0, 1, 100, 100)"));
        query.addBindValue(QStringLiteral("project-v1"));
        query.addBindValue(QStringLiteral("pattern-1"));
        query.addBindValue(gz::domain::PatternSnapshotJson::serialize(snapshotFrom(pattern())));
        QVERIFY2(query.exec(), qPrintable(query.lastError().text()));
    }
    const QString connectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(connectionName);

    const MigrationManager manager;
    const auto migration = manager.migrate();
    QVERIFY2(migration.success, qPrintable(migration.error.message));

    database = DB_CNT_POOL->getSqlDatabase();
    {
        QSqlQuery query(database);
        QVERIFY(query.exec(QStringLiteral(
            "SELECT p.status, s.step_id, s.status, s.has_started, "
            "s.accumulated_elapsed_ms, s.active_started_at "
            "FROM projects p JOIN project_step_states s ON s.project_id = p.id "
            "WHERE p.id = 'project-v1'")));
        QVERIFY(query.next());
        QCOMPARE(query.value(0).toString(), QStringLiteral("active"));
        QCOMPARE(query.value(1).toString(), QStringLiteral("step-1"));
        QCOMPARE(query.value(2).toString(), QStringLiteral("active"));
        QCOMPARE(query.value(3).toInt(), 1);
        QCOMPARE(query.value(4).toLongLong(), 0);
        QVERIFY(query.value(5).isNull());
        QVERIFY(!query.next());
    }
    const QString verificationConnectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(verificationConnectionName);
}

void DatabaseRepositoryTest::futureSchemaVersionIsRejected()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("future.sqlite")));

    QSqlDatabase database = DB_CNT_POOL->getSqlDatabase();
    {
        QSqlQuery query(database);
        QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 99")));
    }
    const QString connectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(connectionName);

    const auto result = MigrationManager().migrate();

    QVERIFY(!result.success);
    QCOMPARE(result.error.code, DatabaseErrorCode::UnsupportedSchemaVersion);
}

void DatabaseRepositoryTest::failedMigrationRollsBackSchema()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("rollback.sqlite")));

    QSqlDatabase database = DB_CNT_POOL->getSqlDatabase();
    {
        QSqlQuery query(database);
        QVERIFY(query.exec(QStringLiteral("CREATE TABLE patterns(id TEXT PRIMARY KEY)")));
    }
    const QString connectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(connectionName);

    const auto migration = MigrationManager().migrate();

    QVERIFY(!migration.success);
    const auto version = MigrationManager().currentVersion();
    QVERIFY(version.isSuccess());
    QCOMPARE(*version.value, 0);

    database = DB_CNT_POOL->getSqlDatabase();
    QVERIFY(!database.tables().contains(QStringLiteral("rounds")));
    const QString verificationConnectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(verificationConnectionName);
}

void DatabaseRepositoryTest::repositoriesPreserveProjectSnapshotAndAssetReferences()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("repositories.sqlite")));
    const auto migration = MigrationManager().migrate();
    QVERIFY2(migration.success, qPrintable(migration.error.message));

    const ImageAssetRepository assetRepository;
    const PatternRepository patternRepository;
    const ActiveProjectRepository projectRepository;
    QVERIFY(assetRepository.insert(imageAsset()).success);

    Pattern sourcePattern = pattern();
    QVERIFY(patternRepository.save(sourcePattern).success);
    const auto storedPattern = patternRepository.load(sourcePattern.id);
    QVERIFY(storedPattern.isSuccess());
    QCOMPARE(*storedPattern.value, sourcePattern);

    const PatternSnapshot originalSnapshot = snapshotFrom(sourcePattern);
    const ActiveProject project(QStringLiteral("project-1"),
                                sourcePattern.id,
                                originalSnapshot,
                                {0, 0, 1},
                                200,
                                200,
                                {{QStringLiteral("step-1"),
                                  gz::domain::StepExecutionStatus::Active,
                                  true,
                                  0,
                                  200}});
    QVERIFY(projectRepository.create(project).success);

    sourcePattern.name = QStringLiteral("修改后的名称");
    sourcePattern.updatedAt = 300;
    const auto blockedEdit = patternRepository.save(sourcePattern);
    QVERIFY(!blockedEdit.success);
    QCOMPARE(blockedEdit.error.code, DatabaseErrorCode::Conflict);

    auto storedProject = projectRepository.load();
    QVERIFY(storedProject.isSuccess());
    QCOMPARE(storedProject.value->patternSnapshot(), originalSnapshot);
    QVERIFY(projectRepository.updateProgress(project.id(), {0, 0, 2}, 300).success);
    storedProject = projectRepository.load();
    QVERIFY(storedProject.isSuccess());
    QCOMPARE(storedProject.value->progress().currentRepeat, 2);

    const auto unsafeProgress = projectRepository.updateProgress(project.id(), {0, 1, 1}, 325);
    QVERIFY(!unsafeProgress.success);
    QCOMPARE(unsafeProgress.error.code, DatabaseErrorCode::InvalidData);
    storedProject = projectRepository.load();
    QVERIFY(storedProject.isSuccess());
    QCOMPARE(storedProject.value->progress(), gz::domain::ProjectProgress({0, 0, 2}));

    storedProject.value->updateExecution(
        {0, 2, 1},
        {{QStringLiteral("step-1"),
          gz::domain::StepExecutionStatus::Completed,
          true,
          75,
          std::nullopt},
         {QStringLiteral("step-2"),
          gz::domain::StepExecutionStatus::Skipped,
          false,
          0,
          std::nullopt},
         {QStringLiteral("step-3"),
          gz::domain::StepExecutionStatus::Active,
          true,
          0,
          350}},
        350);
    QVERIFY(projectRepository.updateExecutionState(*storedProject.value).success);
    storedProject = projectRepository.load();
    QVERIFY(storedProject.isSuccess());
    QCOMPARE(storedProject.value->progress(), gz::domain::ProjectProgress({0, 2, 1}));
    QCOMPARE(storedProject.value->stepStates().size(), 3);
    QCOMPARE(storedProject.value->stepStates().at(0).accumulatedElapsedMs, 75);
    QCOMPARE(storedProject.value->stepStates().at(1).status,
             gz::domain::StepExecutionStatus::Skipped);
    QCOMPARE(storedProject.value->stepStates().at(2).activeStartedAt,
             std::optional<qint64>(350));

    const ActiveProject conflictingProject(QStringLiteral("project-2"),
                                           sourcePattern.id,
                                           snapshotFrom(sourcePattern),
                                           {0, 0, 1},
                                           400,
                                           400,
                                           {{QStringLiteral("step-1"),
                                             gz::domain::StepExecutionStatus::Active,
                                             true,
                                             0,
                                             400}});
    const auto conflict = projectRepository.create(conflictingProject);
    QVERIFY(!conflict.success);
    QCOMPARE(conflict.error.code, DatabaseErrorCode::Conflict);

    const auto blockedRemove = patternRepository.remove(sourcePattern.id);
    QVERIFY(!blockedRemove.success);
    QCOMPARE(blockedRemove.error.code, DatabaseErrorCode::Conflict);
    QVERIFY(projectRepository.load().isSuccess());
    const auto protectedAsset = assetRepository.removeIfUnreferenced(QStringLiteral("asset-1"));
    QVERIFY(protectedAsset.isSuccess());
    QVERIFY(!*protectedAsset.value);

    QVERIFY(projectRepository.remove(project.id()).success);
    QVERIFY(patternRepository.remove(sourcePattern.id).success);
    const auto removedAsset = assetRepository.removeIfUnreferenced(QStringLiteral("asset-1"));
    QVERIFY(removedAsset.isSuccess());
    QVERIFY(*removedAsset.value);
}

void DatabaseRepositoryTest::creatingAndSwitchingProjectsPausesTimersAtomically()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("multi-project.sqlite")));
    QVERIFY(MigrationManager().migrate().success);

    Pattern firstPattern = pattern();
    firstPattern.imageCards.clear();
    Pattern secondPattern = firstPattern;
    secondPattern.id = QStringLiteral("pattern-2");
    secondPattern.name = QStringLiteral("小兔");
    secondPattern.rounds[0].id = QStringLiteral("round-2");
    secondPattern.rounds[0].steps[0].id = QStringLiteral("step-2-1");
    secondPattern.rounds[0].steps[1].id = QStringLiteral("step-2-2");
    secondPattern.rounds[0].steps[2].id = QStringLiteral("step-2-3");

    const PatternRepository patterns;
    const ActiveProjectRepository projects;
    QVERIFY(patterns.save(firstPattern).success);
    QVERIFY(patterns.save(secondPattern).success);

    const ActiveProject first(QStringLiteral("project-1"), firstPattern.id,
                              snapshotFrom(firstPattern), {0, 0, 1}, 100, 100,
                              {{QStringLiteral("step-1"),
                                gz::domain::StepExecutionStatus::Active, true, 0, 100}});
    QVERIFY(projects.create(first).success);

    const ActiveProject second(QStringLiteral("project-2"), secondPattern.id,
                               snapshotFrom(secondPattern), {0, 0, 1}, 160, 160,
                               {{QStringLiteral("step-2-1"),
                                 gz::domain::StepExecutionStatus::Active, true, 0, 160}});
    QVERIFY(projects.create(second).success);

    const auto pausedFirst = projects.load(QStringLiteral("project-1"));
    QVERIFY(pausedFirst.isSuccess());
    QCOMPARE(pausedFirst.value->status(), gz::domain::ProjectStatus::Paused);
    QCOMPARE(pausedFirst.value->stepStates().first().accumulatedElapsedMs, 60);
    QVERIFY(!pausedFirst.value->stepStates().first().activeStartedAt.has_value());
    QCOMPARE(projects.load().value->id(), QStringLiteral("project-2"));

    const auto all = projects.loadAll();
    QVERIFY(all.isSuccess());
    QCOMPARE(all.value->size(), 2);
    const auto exists = projects.existsForPattern(firstPattern.id);
    QVERIFY(exists.isSuccess());
    QVERIFY(*exists.value);

    QVERIFY(projects.activate(QStringLiteral("project-1"), 200).success);
    const auto activeFirst = projects.load();
    QVERIFY(activeFirst.isSuccess());
    QCOMPARE(activeFirst.value->id(), QStringLiteral("project-1"));
    QCOMPARE(activeFirst.value->status(), gz::domain::ProjectStatus::Active);
    QCOMPARE(activeFirst.value->stepStates().first().activeStartedAt,
             std::optional<qint64>(200));
    const auto pausedSecond = projects.load(QStringLiteral("project-2"));
    QVERIFY(pausedSecond.isSuccess());
    QCOMPARE(pausedSecond.value->status(), gz::domain::ProjectStatus::Paused);
    QCOMPARE(pausedSecond.value->stepStates().first().accumulatedElapsedMs, 40);
    QVERIFY(!pausedSecond.value->stepStates().first().activeStartedAt.has_value());
}

void DatabaseRepositoryTest::completionSummaryAndProjectRemovalAreAtomic()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("completion.sqlite")));
    QVERIFY(MigrationManager().migrate().success);

    Pattern source = pattern();
    source.imageCards.clear();
    const PatternRepository patterns;
    const ActiveProjectRepository projects;
    const CompletionSummaryRepository summaries;
    QVERIFY(patterns.save(source).success);
    const ActiveProject project(QStringLiteral("project-complete"), source.id,
                                snapshotFrom(source), {0, 2, 1}, 100, 250,
                                {{QStringLiteral("step-1"),
                                  gz::domain::StepExecutionStatus::Completed, true, 80,
                                  std::nullopt},
                                 {QStringLiteral("step-2"),
                                  gz::domain::StepExecutionStatus::Completed, true, 40,
                                  std::nullopt},
                                 {QStringLiteral("step-3"),
                                  gz::domain::StepExecutionStatus::Active, true, 30, 250}});
    QVERIFY(projects.create(project).success);

    QVERIFY(summaries.completeProject(
        project.id(), {QStringLiteral("summary-1"), source.id, 300, 200}).success);
    QCOMPARE(projects.load(project.id()).error.code, DatabaseErrorCode::NotFound);
    const auto history = summaries.loadForPattern(source.id);
    QVERIFY(history.isSuccess());
    QCOMPARE(history.value->size(), 1);
    QCOMPARE(history.value->first().totalElapsedMs, 200);
    QCOMPARE(history.value->first().completedAt, 300);

    const auto duplicate = summaries.completeProject(
        project.id(), {QStringLiteral("summary-2"), source.id, 400, 300});
    QVERIFY(!duplicate.success);
    QCOMPARE(duplicate.error.code, DatabaseErrorCode::NotFound);
    QCOMPARE(summaries.loadForPattern(source.id).value->size(), 1);
}

void DatabaseRepositoryTest::patternImageServiceCopiesAndRemovesPrivateAsset()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("image-service.sqlite")));
    QVERIFY(MigrationManager().migrate().success);

    const QString sourcePath = directory.filePath(QStringLiteral("source.png"));
    QImage source(64, 48, QImage::Format_ARGB32_Premultiplied);
    source.fill(QColor(QStringLiteral("#81986B")));
    QVERIFY(source.save(sourcePath));

    ImageAssetRepository repository;
    int idIndex = 0;
    gz::application::PatternImageService service(
            repository, directory.path(), [] { return 500; }, [&idIndex] {
                return idIndex++ == 0 ? QStringLiteral("asset-copy")
                                      : QStringLiteral("card-copy");
            });
    const auto imported = service.importImage(QUrl::fromLocalFile(sourcePath));
    QVERIFY2(imported.isSuccess(), qPrintable(imported.error.message));
    QCOMPARE(imported.value->id, QStringLiteral("card-copy"));
    QCOMPARE(imported.value->localAssetKey, QStringLiteral("asset-copy"));
    const QUrl privateUrl = service.localUrl(QStringLiteral("asset-copy"));
    QVERIFY(privateUrl.isLocalFile());
    QVERIFY(QFileInfo::exists(privateUrl.toLocalFile()));
    QVERIFY(privateUrl.toLocalFile() != sourcePath);

    const auto removed = service.removeIfUnreferenced(QStringLiteral("asset-copy"));
    QVERIFY(removed.isSuccess());
    QVERIFY(*removed.value);
    QVERIFY(!QFileInfo::exists(privateUrl.toLocalFile()));
}

QTEST_GUILESS_MAIN(DatabaseRepositoryTest)

#include "databaserepositorytest.moc"
