#include "database/migration/migrationmanager.h"

#include "database/base/scopeddatabaseconnection.h"

#include <QFile>
#include <QSqlError>
#include <QSqlQuery>

void initializeMigrationResources()
{
    Q_INIT_RESOURCE(migration_resources);
}

namespace gz::database {
namespace {

DatabaseValueResult<int> readCurrentVersion(QSqlDatabase &database)
{
    QSqlQuery query(database);
    if (!query.exec(QStringLiteral("PRAGMA user_version")) || !query.next()) {
        return DatabaseValueResult<int>::failed(DatabaseErrorCode::Query,
                                                query.lastError().text());
    }
    return DatabaseValueResult<int>::succeeded(query.value(0).toInt());
}

DatabaseWriteResult rollbackWithError(QSqlDatabase &database,
                                      DatabaseErrorCode code,
                                      const QString &message)
{
    database.rollback();
    return DatabaseWriteResult::failed(code, message);
}

DatabaseWriteResult executeMigration(QSqlDatabase &database, int version)
{
    static const QStringList migrationFiles{
        {},
        QStringLiteral("001_initial.sql"),
        QStringLiteral("002_step_execution_state.sql"),
        QStringLiteral("003_pattern_metadata_and_projects.sql"),
    };
    if (version < 1 || version >= migrationFiles.size()) {
        return DatabaseWriteResult::failed(
            DatabaseErrorCode::MigrationResource,
            QStringLiteral("未注册 schema version %1 的迁移资源").arg(version));
    }
    const QString resourcePath = QStringLiteral(":/gzapp/database/migrations/%1")
                                     .arg(migrationFiles.at(version));
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::MigrationResource,
                                           QStringLiteral("无法读取迁移资源：%1").arg(resourcePath));
    }

    if (!database.transaction()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           database.lastError().text());
    }

    const QString script = QString::fromUtf8(file.readAll());
    const QStringList statements = script.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &statement : statements) {
        if (statement.trimmed().isEmpty())
            continue;

        QSqlQuery query(database);
        if (!query.exec(statement.trimmed())) {
            return rollbackWithError(database, DatabaseErrorCode::Query,
                                     query.lastError().text());
        }
    }

    QSqlQuery versionQuery(database);
    if (!versionQuery.exec(QStringLiteral("PRAGMA user_version = %1").arg(version))) {
        return rollbackWithError(database, DatabaseErrorCode::Query,
                                 versionQuery.lastError().text());
    }
    if (!database.commit()) {
        return rollbackWithError(database, DatabaseErrorCode::Transaction,
                                 database.lastError().text());
    }
    return DatabaseWriteResult::succeeded();
}

} // namespace

DatabaseValueResult<int> MigrationManager::currentVersion() const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseValueResult<int>::failed(DatabaseErrorCode::Connection,
                                                connection.errorText());
    }
    return readCurrentVersion(connection.database());
}

DatabaseWriteResult MigrationManager::migrate() const
{
    initializeMigrationResources();

    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }

    DatabaseValueResult<int> versionResult = readCurrentVersion(connection.database());
    if (!versionResult.isSuccess())
        return DatabaseWriteResult::failed(versionResult.error.code, versionResult.error.message);

    int version = *versionResult.value;
    if (version > kCurrentSchemaVersion) {
        return DatabaseWriteResult::failed(
                DatabaseErrorCode::UnsupportedSchemaVersion,
                QStringLiteral("数据库版本 %1 高于当前支持版本 %2")
                        .arg(version)
                        .arg(kCurrentSchemaVersion));
    }

    while (version < kCurrentSchemaVersion) {
        const DatabaseWriteResult result = executeMigration(connection.database(), version + 1);
        if (!result.success)
            return result;
        ++version;
    }
    return DatabaseWriteResult::succeeded();
}

} // namespace gz::database
