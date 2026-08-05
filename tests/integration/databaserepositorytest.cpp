#include "database/base/dbconnectionpool.h"
#include "database/migration/migrationmanager.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/imageassetrepository.h"
#include "database/sp_call/patternrepository.h"
#include "domain/activeproject.h"
#include "domain/patternsnapshotjson.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

using gz::database::ActiveProjectRepository;
using gz::database::DatabaseErrorCode;
using gz::database::ImageAssetRepository;
using gz::database::MigrationManager;
using gz::database::PatternRepository;
using gz::domain::ActiveProject;
using gz::domain::ImageAsset;
using gz::domain::Pattern;
using gz::domain::PatternSnapshot;
using gz::domain::PatternStatus;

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
            value.imageCards};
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
    void migrationCreatesVersionOneSchema();
    void versionOneActiveProjectMigratesToPausedStepState();
    void failedMigrationRollsBackSchema();
    void futureSchemaVersionIsRejected();
    void repositoriesPreserveProjectSnapshotAndAssetReferences();
};

void DatabaseRepositoryTest::cleanup()
{
    DB_CNT_POOL->closeCurrentThreadConnections();
}

void DatabaseRepositoryTest::migrationCreatesVersionOneSchema()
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
    QVERIFY(tables.contains(QStringLiteral("active_project")));
    QVERIFY(tables.contains(QStringLiteral("active_project_asset_refs")));
    QVERIFY(tables.contains(QStringLiteral("active_project_step_states")));
    const QString connectionName = database.connectionName();
    database = {};
    DB_CNT_POOL->release(connectionName);
}

void DatabaseRepositoryTest::versionOneActiveProjectMigratesToPausedStepState()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("v1-to-v2.sqlite")));

    const MigrationManager manager;
    QVERIFY(manager.migrate().success);

    QSqlDatabase database = DB_CNT_POOL->getSqlDatabase();
    {
        QSqlQuery query(database);
        QVERIFY(query.exec(QStringLiteral("DROP TABLE active_project_step_states")));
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

    const auto migration = manager.migrate();
    QVERIFY2(migration.success, qPrintable(migration.error.message));

    database = DB_CNT_POOL->getSqlDatabase();
    {
        QSqlQuery query(database);
        QVERIFY(query.exec(QStringLiteral(
            "SELECT step_id, status, has_started, accumulated_elapsed_ms, active_started_at "
            "FROM active_project_step_states WHERE active_project_id = 'project-v1'")));
        QVERIFY(query.next());
        QCOMPARE(query.value(0).toString(), QStringLiteral("step-1"));
        QCOMPARE(query.value(1).toString(), QStringLiteral("active"));
        QCOMPARE(query.value(2).toInt(), 1);
        QCOMPARE(query.value(3).toLongLong(), 0);
        QVERIFY(query.value(4).isNull());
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
    QVERIFY(patternRepository.save(sourcePattern).success);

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

    QVERIFY(patternRepository.remove(sourcePattern.id).success);
    QVERIFY(projectRepository.load().isSuccess());
    const auto protectedAsset = assetRepository.removeIfUnreferenced(QStringLiteral("asset-1"));
    QVERIFY(protectedAsset.isSuccess());
    QVERIFY(!*protectedAsset.value);

    QVERIFY(projectRepository.remove(project.id()).success);
    const auto removedAsset = assetRepository.removeIfUnreferenced(QStringLiteral("asset-1"));
    QVERIFY(removedAsset.isSuccess());
    QVERIFY(*removedAsset.value);
}

QTEST_GUILESS_MAIN(DatabaseRepositoryTest)

#include "databaserepositorytest.moc"
