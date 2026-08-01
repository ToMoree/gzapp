#include "dbconnectionpool.h"

#include <QDebug>
#include <QMetaObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QThread>
#include <QTimer>
#include <QUuid>

#include <limits>
#include <utility>

namespace
{
constexpr auto kTestSql = "SELECT 1";
constexpr auto kDatabaseType = "db_type";
constexpr auto kDatabaseHost = "db_host";
constexpr auto kDatabasePort = "db_port";
constexpr auto kDatabaseUser = "db_user";
constexpr auto kDatabasePassword = "db_password";
constexpr auto kDatabaseName = "db_name";
constexpr auto kDatabaseOptions = "db_options";
}

QMutex DBConnectionPool::mMutex;
std::once_flag DBConnectionPool::mOnceFlag;
int DBConnectionPool::mAutoReleaseMsec = 3000;
int DBConnectionPool::mMaxCntCount = 100;
QStringList DBConnectionPool::mCntNames;
QStringList DBConnectionPool::mIdleCntNames;
QMap<QString, QTimer*> DBConnectionPool::mConnectionToTimerMap;
QVariantMap DBConnectionPool::mCntParameter;

DBConnectionPool::DBConnectionPool(QObject* parent)
    : QObject(parent)
{
}

DBConnectionPool* DBConnectionPool::getInstance()
{
    static DBConnectionPool* instance = nullptr;
    std::call_once(mOnceFlag, [] {
        instance = new DBConnectionPool;
    });
    return instance;
}

quintptr DBConnectionPool::currentThreadKey()
{
    return reinterpret_cast<quintptr>(QThread::currentThread());
}

QSqlDatabase DBConnectionPool::createConnection(const QString& connectionName)
{
    if (QSqlDatabase::contains(connectionName)) {
        QSqlDatabase database = QSqlDatabase::database(connectionName, false);
        if (!database.isOpen() && !database.open()) {
            qWarning() << "Failed to reopen database:" << database.lastError().text();
            return {};
        }

        QSqlQuery probe(database);
        if (!probe.exec(kTestSql)) {
            database.close();
            if (!database.open()) {
                qWarning() << "Database probe and reopen failed:" << database.lastError().text();
                return {};
            }
        }
        return database;
    }

    if (mCntParameter.isEmpty()) {
        qWarning() << "Database connection parameters are empty.";
        return {};
    }

    const QString databaseType = mCntParameter.value(kDatabaseType).toString().toUpper();
    if (!QSqlDatabase::drivers().contains(databaseType)) {
        qWarning() << "Qt SQL driver is unavailable:" << databaseType
                   << "available drivers:" << QSqlDatabase::drivers();
        return {};
    }

    QSqlDatabase database = QSqlDatabase::addDatabase(databaseType, connectionName);
    database.setDatabaseName(mCntParameter.value(kDatabaseName).toString());
    database.setConnectOptions(mCntParameter.value(kDatabaseOptions).toString());

    if (databaseType != QStringLiteral("QSQLITE")) {
        QString host = mCntParameter.value(kDatabaseHost).toString();
        QString port = mCntParameter.value(kDatabasePort).toString();
        if (host.contains(':')) {
            port = host.section(':', 1, 1);
            host = host.section(':', 0, 0);
        }
        database.setHostName(host);
        database.setPort(port.toInt());
        database.setUserName(mCntParameter.value(kDatabaseUser).toString());
        database.setPassword(mCntParameter.value(kDatabasePassword).toString());
    }

    if (!database.open()) {
        qWarning() << "Failed to create database connection:" << database.lastError().text();
        database = {};
        QSqlDatabase::removeDatabase(connectionName);
        return {};
    }

    if (databaseType == QStringLiteral("QSQLITE")) {
        QSqlQuery pragma(database);
        pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
        pragma.exec(QStringLiteral("PRAGMA busy_timeout = 5000"));
    }

    return database;
}

QSqlDatabase DBConnectionPool::getSqlDatabase()
{
    QMutexLocker locker(&mMutex);
    const QString threadPrefix = QStringLiteral("SQL_CNT_NAME-%1-").arg(currentThreadKey());

    QString reusableName;
    for (const QString& connectionName : std::as_const(mIdleCntNames)) {
        if (connectionName.startsWith(threadPrefix)) {
            reusableName = connectionName;
            break;
        }
    }

    if (!reusableName.isEmpty()) {
        if (QTimer* timer = mConnectionToTimerMap.value(reusableName)) {
            QMetaObject::invokeMethod(timer, &QTimer::stop, Qt::AutoConnection);
        }
        mIdleCntNames.removeOne(reusableName);
        QSqlDatabase database = createConnection(reusableName);
        if (database.isOpen()) {
            return database;
        }
    }

    if (mCntNames.size() >= mMaxCntCount) {
        qWarning() << "Database connection limit reached:" << mMaxCntCount;
        return {};
    }

    const QString connectionName =
        QStringLiteral("SQL_CNT_NAME-%1-%2")
            .arg(currentThreadKey())
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));

    QSqlDatabase database = createConnection(connectionName);
    if (!database.isOpen()) {
        return {};
    }

    mCntNames.append(connectionName);

    auto* timer = new QTimer;
    timer->setSingleShot(true);
    timer->setInterval(mAutoReleaseMsec);
    mConnectionToTimerMap.insert(connectionName, timer);
    QObject::connect(timer, &QTimer::timeout, [connectionName] {
        removeSqlDatabase(connectionName);
    });
    QObject::connect(QThread::currentThread(), &QThread::finished, getInstance(),
                     [connectionName] {
                         removeSqlDatabase(connectionName);
                     },
                     Qt::DirectConnection);

    return database;
}

void DBConnectionPool::release(const QString& connectionName)
{
    if (connectionName.isEmpty()) {
        return;
    }

    QMutexLocker locker(&mMutex);
    if (!mCntNames.contains(connectionName) || mIdleCntNames.contains(connectionName)) {
        return;
    }

    mIdleCntNames.append(connectionName);
    if (QTimer* timer = mConnectionToTimerMap.value(connectionName)) {
        const int timeout = mAutoReleaseMsec;
        QMetaObject::invokeMethod(timer, [timer, timeout] {
            timer->start(timeout);
        }, Qt::AutoConnection);
    }
}

void DBConnectionPool::closeCurrentThreadConnections()
{
    const QString threadPrefix = QStringLiteral("SQL_CNT_NAME-%1-").arg(currentThreadKey());
    QStringList connectionNames;
    {
        QMutexLocker locker(&mMutex);
        for (const QString& connectionName : std::as_const(mCntNames)) {
            if (connectionName.startsWith(threadPrefix)) {
                connectionNames.append(connectionName);
            }
        }
    }

    for (const QString& connectionName : std::as_const(connectionNames)) {
        removeSqlDatabase(connectionName);
    }
}

void DBConnectionPool::removeSqlDatabase(const QString& connectionName)
{
    QTimer* timer = nullptr;
    {
        QMutexLocker locker(&mMutex);
        if (!mCntNames.removeOne(connectionName)) {
            return;
        }
        mIdleCntNames.removeOne(connectionName);
        timer = mConnectionToTimerMap.take(connectionName);
    }

    if (QSqlDatabase::contains(connectionName)) {
        {
            QSqlDatabase database = QSqlDatabase::database(connectionName, false);
            database.close();
        }
        QSqlDatabase::removeDatabase(connectionName);
    }

    delete timer;
}

void DBConnectionPool::setConnectParameter(const QVariantMap& parameters)
{
    QMutexLocker locker(&mMutex);
    mCntParameter = parameters;
}

void DBConnectionPool::setAutocloseTimeout(qint64 milliseconds)
{
    QMutexLocker locker(&mMutex);
    mAutoReleaseMsec = qBound(0, milliseconds, qint64(std::numeric_limits<int>::max()));
}

void DBConnectionPool::setMaxCntCount(int maximumCount)
{
    QMutexLocker locker(&mMutex);
    mMaxCntCount = qMax(1, maximumCount);
}
