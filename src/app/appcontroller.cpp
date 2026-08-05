#include "appcontroller.h"

#include "database/base/dbconnectionpool.h"
#include "database/migration/migrationmanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace
{
QString configuredDatabasePath()
{
    const QString overridePath = QCoreApplication::instance()
                                         ->property("gzAppDatabasePath")
                                         .toString();
    if (!overridePath.isEmpty()) {
        return QDir::cleanPath(QFileInfo(overridePath).absoluteFilePath());
    }

    const QString dataDirectory =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory.isEmpty()) {
        return {};
    }
    return QDir(dataDirectory).filePath(QStringLiteral("gz_app.sqlite"));
}
}

AppController::AppController(QObject *parent)
    : QObject(parent)
{
    initialize();
}

AppController::~AppController()
{
    DB_CNT_POOL->closeCurrentThreadConnections();
}

bool AppController::initializationComplete() const noexcept
{
    return m_initializationComplete;
}

bool AppController::isReady() const noexcept
{
    return m_ready;
}

QString AppController::statusText() const
{
    return m_statusText;
}

QString AppController::databasePath() const
{
    return m_databasePath;
}

int AppController::schemaVersion() const noexcept
{
    return m_schemaVersion;
}

void AppController::initialize()
{
    setInitializationComplete(false);
    setReady(false);
    setSchemaVersion(0);

    const QString path = configuredDatabasePath();
    setDatabasePath(path);
    if (path.isEmpty()) {
        setStatusText(tr("无法确定应用数据目录。"));
        setInitializationComplete(true);
        return;
    }

    const QString parentDirectory = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(parentDirectory)) {
        setStatusText(tr("无法创建数据库目录：%1").arg(parentDirectory));
        setInitializationComplete(true);
        return;
    }

    DB_CNT_POOL->closeCurrentThreadConnections();
    DB_CNT_POOL->setConnectParameter({
            {QStringLiteral("db_type"), QStringLiteral("QSQLITE")},
            {QStringLiteral("db_name"), path},
    });

    const gz::database::MigrationManager migrationManager;
    const gz::database::DatabaseWriteResult migration = migrationManager.migrate();
    if (!migration.success) {
        setStatusText(tr("数据库初始化失败：%1").arg(migration.error.message));
        setInitializationComplete(true);
        return;
    }

    const gz::database::DatabaseValueResult<int> version = migrationManager.currentVersion();
    if (!version.isSuccess()) {
        setStatusText(tr("无法读取数据库版本：%1").arg(version.error.message));
        setInitializationComplete(true);
        return;
    }

    setSchemaVersion(*version.value);
    setStatusText(tr("应用基础环境已就绪"));
    setReady(true);
    setInitializationComplete(true);
}

void AppController::setInitializationComplete(bool complete)
{
    if (m_initializationComplete == complete)
        return;

    m_initializationComplete = complete;
    emit initializationCompleteChanged();
}

void AppController::setReady(bool ready)
{
    if (m_ready == ready)
        return;

    m_ready = ready;
    emit readyChanged();
}

void AppController::setStatusText(const QString &statusText)
{
    if (m_statusText == statusText)
        return;

    m_statusText = statusText;
    emit statusTextChanged();
}

void AppController::setDatabasePath(const QString &databasePath)
{
    if (m_databasePath == databasePath)
        return;

    m_databasePath = databasePath;
    emit databasePathChanged();
}

void AppController::setSchemaVersion(int schemaVersion)
{
    if (m_schemaVersion == schemaVersion)
        return;

    m_schemaVersion = schemaVersion;
    emit schemaVersionChanged();
}
