#pragma once

#include <QMap>
#include <QMutex>
#include <QObject>
#include <QSqlDatabase>
#include <QStringList>
#include <QVariantMap>

#include <mutex>

class QTimer;

#if defined(DB_CNT_POOL)
#undef DB_CNT_POOL
#endif

#define DB_CNT_POOL DBConnectionPool::getInstance()

class DBConnectionPool final : public QObject
{
    Q_OBJECT

public:
    DBConnectionPool(const DBConnectionPool&) = delete;
    DBConnectionPool& operator=(const DBConnectionPool&) = delete;

    static DBConnectionPool* getInstance();
    static QSqlDatabase getSqlDatabase();
    static void release(const QString& connectionName);
    static void closeCurrentThreadConnections();

    static void setConnectParameter(const QVariantMap& parameters);
    static void setAutocloseTimeout(qint64 milliseconds);
    static void setMaxCntCount(int maximumCount);

private:
    explicit DBConnectionPool(QObject* parent = nullptr);

    static QSqlDatabase createConnection(const QString& connectionName);
    static void removeSqlDatabase(const QString& connectionName);
    static quintptr currentThreadKey();

    static QVariantMap mCntParameter;
    static int mMaxCntCount;
    static int mAutoReleaseMsec;
    static QStringList mCntNames;
    static QStringList mIdleCntNames;
    static QMap<QString, QTimer*> mConnectionToTimerMap;
    static QMutex mMutex;
    static std::once_flag mOnceFlag;
};
