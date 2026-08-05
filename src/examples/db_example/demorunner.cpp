#include "demorunner.h"

#include "database/base/dbconnectionpool.h"
#include "database/base/deleter.h"
#include "database/base/inserter.h"
#include "database/base/query.h"
#include "database/base/selector.h"
#include "database/base/updater.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QThread>
#include <QThreadPool>
#include <QtConcurrentRun>

#include <atomic>
#include <exception>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr auto kTableName = "demo_items";

const QStringList kStepNames = {
        QStringLiteral("初始化数据库"),
        QStringLiteral("插入数据"),
        QStringLiteral("查询与 JOIN"),
        QStringLiteral("更新数据"),
        QStringLiteral("事务提交"),
        QStringLiteral("事务回滚"),
        QStringLiteral("删除数据"),
        QStringLiteral("多线程写入"),
};

const QStringList kStepDescriptions = {
        QStringLiteral("重建表；demo_items=0 行，demo_groups 有 default"),
        QStringLiteral("新增 alpha，value=10，group_id=1；总数=1"),
        QStringLiteral("只读无变化；验证 alpha 及其 default 分组"),
        QStringLiteral("将 alpha.value 从 10 改为 20；总数=1"),
        QStringLiteral("原子新增 commit-a 和 commit-b；总数=3"),
        QStringLiteral("故意触发失败；rollback-only 不应存在，总数仍为 3"),
        QStringLiteral("删除 commit-a，保留 alpha 和 commit-b；总数=2"),
        QStringLiteral("新增 32 条 worker-* 记录；最终总数=34"),
};

class ConnectionCleanup final
{
public:
    ~ConnectionCleanup()
    {
        DB_CNT_POOL->closeCurrentThreadConnections();
    }
};

int rowCount()
{
    Query query(kTableName, QStringLiteral("id"));
    return query.select({QStringLiteral("COUNT(*) AS total")})
            .retType(Selector::RET_TYPE_VALUE)
            .perform()
            .toInt();
}
}

DemoRunner::DemoRunner(QObject *parent)
    : QObject(parent)
    , m_stepStatuses(kStepNames.size(), QStringLiteral("待执行"))
{
    connect(&m_watcher, &QFutureWatcher<TestResult>::finished, this, [this] {
        handleStepResult(m_watcher.result());
    });
}

DemoRunner::~DemoRunner()
{
    m_watcher.waitForFinished();
}

QString DemoRunner::status() const
{
    return m_status;
}

QStringList DemoRunner::logLines() const
{
    return m_logLines;
}

QString DemoRunner::databasePath() const
{
    const QVariant configuredPath = QCoreApplication::instance()->property("dbExampleDatabasePath");
    if (configuredPath.isValid() && !configuredPath.toString().isEmpty()) {
        return configuredPath.toString();
    }
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("db_example.sqlite"));
}

QStringList DemoRunner::stepNames() const
{
    return kStepNames;
}

QStringList DemoRunner::stepDescriptions() const
{
    return kStepDescriptions;
}

QStringList DemoRunner::stepStatuses() const
{
    return m_stepStatuses;
}

int DemoRunner::nextStepIndex() const
{
    return m_nextStepIndex;
}

bool DemoRunner::running() const
{
    return m_running;
}

bool DemoRunner::passed() const
{
    return m_passed;
}

bool DemoRunner::lastStepPassed() const
{
    return m_lastStepPassed;
}

void DemoRunner::runStep(int stepIndex)
{
    if (m_running || stepIndex != m_nextStepIndex || stepIndex < 0 || stepIndex >= kStepNames.size()) {
        return;
    }

    m_runAll = false;
    startStep(stepIndex);
}

void DemoRunner::runAllTests()
{
    if (m_running) {
        return;
    }

    resetState();
    m_runAll = true;
    startStep(0);
}

void DemoRunner::resetDemo()
{
    if (m_running) {
        return;
    }
    resetState();
}

void DemoRunner::resetState()
{
    m_runAll = false;
    m_nextStepIndex = 0;
    m_activeStepIndex = -1;
    m_stepStatuses.fill(QStringLiteral("待执行"));
    m_logLines.clear();
    m_status = QStringLiteral("尚未运行");
    m_passed = false;
    m_lastStepPassed = false;
    emit stepsChanged();
    emit logLinesChanged();
    emit statusChanged();
    emit passedChanged();
    emit lastStepPassedChanged();
}

void DemoRunner::startStep(int stepIndex)
{
    m_activeStepIndex = stepIndex;
    m_running = true;
    m_lastStepPassed = false;
    m_stepStatuses[stepIndex] = QStringLiteral("运行中");
    m_status = QStringLiteral("步骤 %1/%2：%3")
                       .arg(stepIndex + 1)
                       .arg(kStepNames.size())
                       .arg(kStepNames.at(stepIndex));
    m_logLines.append(QStringLiteral(""));
    m_logLines.append(QStringLiteral("=== 步骤 %1：%2 ===").arg(stepIndex + 1).arg(kStepNames.at(stepIndex)));
    emit runningChanged();
    emit lastStepPassedChanged();
    emit stepsChanged();
    emit statusChanged();
    emit logLinesChanged();

    const QString path = databasePath();
    m_watcher.setFuture(QtConcurrent::run([this, stepIndex, path] {
        return executeStep(stepIndex, path);
    }));
}

void DemoRunner::handleStepResult(const TestResult &result)
{
    m_logLines.append(result.logLines);
    m_lastStepPassed = result.passed;
    m_stepStatuses[m_activeStepIndex] = result.passed ? QStringLiteral("通过") : QStringLiteral("失败");

    if (result.passed) {
        ++m_nextStepIndex;
        if (m_runAll && m_nextStepIndex < kStepNames.size()) {
            m_status = QStringLiteral("步骤通过，继续执行…");
            emit lastStepPassedChanged();
            emit stepsChanged();
            emit statusChanged();
            emit logLinesChanged();
            startStep(m_nextStepIndex);
            return;
        }
    } else {
        m_runAll = false;
    }

    QThreadPool::globalInstance()->waitForDone(5'000);
    m_running = false;
    m_passed = result.passed && m_nextStepIndex == kStepNames.size();
    if (m_passed) {
        m_status = QStringLiteral("全部步骤通过");
    } else if (result.passed) {
        m_status = QStringLiteral("步骤通过，请核对数据库后继续");
    } else {
        m_status = QStringLiteral("当前步骤失败，请查看日志");
    }

    emit runningChanged();
    emit passedChanged();
    emit lastStepPassedChanged();
    emit stepsChanged();
    emit statusChanged();
    emit logLinesChanged();
}

DemoRunner::TestResult DemoRunner::executeStep(int stepIndex, const QString &path) const
{
    DB_CNT_POOL->closeCurrentThreadConnections();
    ConnectionCleanup cleanup;
    TestResult result;
    bool allPassed = true;

    const auto check = [&result, &allPassed](bool condition, const QString &name, const QString &detail = {}) {
        allPassed = allPassed && condition;
        QString line = condition ? QStringLiteral("[PASS] ") : QStringLiteral("[FAIL] ");
        line += name;
        if (!detail.isEmpty()) {
            line += QStringLiteral(" — ") + detail;
        }
        result.logLines.append(line);
    };

    try {
        if (stepIndex == 0) {
            const QStringList databaseFiles = {
                    path,
                    path + QStringLiteral("-wal"),
                    path + QStringLiteral("-shm"),
            };
            for (const QString &filePath : databaseFiles) {
                if (QFileInfo::exists(filePath) && !QFile::remove(filePath)) {
                    check(false,
                          QStringLiteral("重建数据库"),
                          QStringLiteral("请先关闭 SQLite 查看工具：%1").arg(filePath));
                    result.passed = false;
                    return result;
                }
            }

            DB_CNT_POOL->setConnectParameter({
                    {QStringLiteral("db_type"), QStringLiteral("QSQLITE")},
                    {QStringLiteral("db_name"), path},
            });
            DB_CNT_POOL->setMaxCntCount(16);
            DB_CNT_POOL->setAutocloseTimeout(60'000);

            QSqlDatabase database = DB_CNT_POOL->getSqlDatabase();
            check(database.isValid() && database.isOpen(), QStringLiteral("获取 SQLite 连接"));
            check(database.driverName() == QStringLiteral("QSQLITE"), QStringLiteral("连接驱动为 QSQLITE"));

            QSqlQuery setup(database);
            const bool busyTimeout = setup.exec(QStringLiteral("PRAGMA busy_timeout = 5000"));
            const bool walMode = setup.exec(QStringLiteral("PRAGMA journal_mode = WAL")) && setup.next()
                    && setup.value(0).toString().compare(QStringLiteral("wal"), Qt::CaseInsensitive) == 0;
            const bool createItems = setup.exec(QStringLiteral(
                    "CREATE TABLE demo_items ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "name TEXT NOT NULL UNIQUE,"
                    "value INTEGER NOT NULL,"
                    "group_id INTEGER)"));
            const bool createGroups = setup.exec(QStringLiteral(
                    "CREATE TABLE demo_groups ("
                    "id INTEGER PRIMARY KEY,"
                    "name TEXT NOT NULL UNIQUE)"));
            const bool createGroup = setup.exec(QStringLiteral(
                    "INSERT INTO demo_groups(id, name) VALUES(1, 'default')"));
            check(busyTimeout, QStringLiteral("设置 SQLite busy_timeout"), setup.lastError().text());
            check(walMode, QStringLiteral("启用 SQLite WAL"), setup.lastError().text());
            check(createItems && createGroups, QStringLiteral("创建演示表"), setup.lastError().text());
            check(createGroup && rowCount() == 0, QStringLiteral("初始数据正确"), setup.lastError().text());
            DB_CNT_POOL->release(database.connectionName());
            result.logLines.prepend(QStringLiteral("[INFO] 数据库：%1").arg(path));
        } else if (stepIndex == 1) {
            Query query(kTableName, QStringLiteral("id"));
            const QList<QVariant> ids = query.insert({
                                                        QStringLiteral("name"),
                                                        QStringLiteral("value"),
                                                        QStringLiteral("group_id"),
                                                })
                                           .values({QStringLiteral("alpha"), 10, 1})
                                           .perform();
            check(!query.hasError(), QStringLiteral("Inserter 插入 alpha"), query.lastError().text());
            check(!ids.isEmpty(), QStringLiteral("Inserter 返回主键"));
            check(rowCount() == 1, QStringLiteral("插入后总数为 1"));
        } else if (stepIndex == 2) {
            Query query(kTableName, QStringLiteral("id"));
            const QVariantList rows = query.select({
                                                        QStringLiteral("id"),
                                                        QStringLiteral("name"),
                                                        QStringLiteral("value"),
                                                })
                                              .where(OP::EQ(QStringLiteral("name"), QStringLiteral("alpha")))
                                              .orderBy(QStringLiteral("id"), Order::ASC)
                                              .retType(Selector::RET_TYPE_ARRAY_MAP)
                                              .perform()
                                              .toList();
            check(rows.size() == 1, QStringLiteral("Selector 查询 alpha"), query.lastError().text());
            check(rows.value(0).toMap().value(QStringLiteral("value")).toInt() == 10,
                  QStringLiteral("alpha.value 为 10"));

            Query joinQuery(kTableName, QStringLiteral("id"));
            const QVariantList joinedRows = joinQuery.select({QStringLiteral("name")})
                                                    .join(QStringLiteral("demo_groups"),
                                                          {QStringLiteral("group_id"), QStringLiteral("id")},
                                                          Join::INNER)
                                                    .where(OP::EQ(QStringLiteral("value"), 10))
                                                    .retType(Selector::RET_TYPE_ARRAY_MAP)
                                                    .perform()
                                                    .toList();
            check(joinedRows.size() == 1, QStringLiteral("Selector JOIN 查询"), joinQuery.lastError().text());
            check(rowCount() == 1, QStringLiteral("查询步骤不改变数据"));
        } else if (stepIndex == 3) {
            Query query(kTableName, QStringLiteral("id"));
            const bool updated = query.update({{QStringLiteral("value"), 20}})
                                         .where(OP::EQ(QStringLiteral("name"), QStringLiteral("alpha")))
                                         .perform();
            check(updated && !query.hasError(), QStringLiteral("Updater 更新 alpha"), query.lastError().text());
            const QVariant value = Query(kTableName, QStringLiteral("id"))
                                           .select({QStringLiteral("value")})
                                           .where(OP::EQ(QStringLiteral("name"), QStringLiteral("alpha")))
                                           .retType(Selector::RET_TYPE_VALUE)
                                           .perform();
            check(value.toInt() == 20 && rowCount() == 1, QStringLiteral("alpha.value 已变为 20"));
        } else if (stepIndex == 4) {
            const int beforeCommit = rowCount();
            Query query(kTableName, QStringLiteral("id"));
            const bool committed = query.transact([&query] {
                std::move(query.insert({QStringLiteral("name"), QStringLiteral("value")}))
                        .values({QStringLiteral("commit-a"), 1})
                        .values({QStringLiteral("commit-b"), 2})
                        .perform();
            });
            check(committed && !query.hasError(), QStringLiteral("事务提交"), query.lastError().text());
            check(rowCount() == beforeCommit + 2 && rowCount() == 3, QStringLiteral("提交后总数为 3"));
        } else if (stepIndex == 5) {
            const int beforeRollback = rowCount();
            Query query(kTableName, QStringLiteral("id"));
            const bool committed = query.transact([&query] {
                (void)query.execute({QStringLiteral("INSERT INTO demo_items(name, value) VALUES(?, ?)"),
                                     {QStringLiteral("rollback-only"), 1}});
                (void)query.execute({QStringLiteral("INSERT INTO demo_items(name, value) VALUES(?, ?)"),
                                     {QStringLiteral("alpha"), 99}});
            });
            check(!committed, QStringLiteral("重复键导致事务失败"));
            check(rowCount() == beforeRollback && rowCount() == 3, QStringLiteral("事务已完整回滚"));
            Query verify(kTableName, QStringLiteral("id"));
            const QVariant rollbackCount = verify.select({QStringLiteral("COUNT(*)")})
                                                   .where(OP::EQ(QStringLiteral("name"),
                                                                 QStringLiteral("rollback-only")))
                                                   .retType(Selector::RET_TYPE_VALUE)
                                                   .perform();
            check(rollbackCount.toInt() == 0, QStringLiteral("rollback-only 不存在"));
        } else if (stepIndex == 6) {
            Query query(kTableName, QStringLiteral("id"));
            const bool deleted = query.delete_(OP::EQ(QStringLiteral("name"), QStringLiteral("commit-a"))).perform();
            check(deleted && !query.hasError(), QStringLiteral("Deleter 删除 commit-a"), query.lastError().text());
            check(rowCount() == 2, QStringLiteral("删除后总数为 2"));
        } else if (stepIndex == 7) {
            constexpr int threadCount = 4;
            constexpr int rowsPerThread = 8;
            const int beforeThreads = rowCount();
            std::atomic_bool workersPassed = true;
            QMutex errorMutex;
            QStringList workerErrors;
            std::vector<std::unique_ptr<QThread>> threads;
            threads.reserve(threadCount);

            for (int threadIndex = 0; threadIndex < threadCount; ++threadIndex) {
                threads.emplace_back(QThread::create([threadIndex, &workersPassed, &errorMutex, &workerErrors] {
                    try {
                        Query query(kTableName, QStringLiteral("id"));
                        const bool committed = query.transact([&query, threadIndex] {
                            for (int rowIndex = 0; rowIndex < rowsPerThread; ++rowIndex) {
                                std::move(query.insert({QStringLiteral("name"), QStringLiteral("value")}))
                                        .values({QStringLiteral("worker-%1-%2").arg(threadIndex).arg(rowIndex),
                                                 threadIndex * 100 + rowIndex})
                                        .perform();
                                if (query.hasError()) {
                                    break;
                                }
                            }
                        });
                        if (!committed || query.hasError()) {
                            workersPassed = false;
                            QMutexLocker locker(&errorMutex);
                            workerErrors.append(query.lastError().text());
                        }
                    } catch (const std::exception &exception) {
                        workersPassed = false;
                        QMutexLocker locker(&errorMutex);
                        workerErrors.append(QString::fromUtf8(exception.what()));
                    }
                }));
            }

            for (const auto &thread : threads) {
                thread->start();
            }
            for (const auto &thread : threads) {
                thread->wait();
            }

            const int afterThreads = rowCount();
            check(workersPassed && afterThreads == beforeThreads + threadCount * rowsPerThread,
                  QStringLiteral("多线程事务写入"),
                  workerErrors.join(QStringLiteral(" | ")));
            check(afterThreads == 34, QStringLiteral("多线程写入后总数为 34"));
        } else {
            check(false, QStringLiteral("未知测试步骤"));
        }
    } catch (const std::exception &exception) {
        check(false, QStringLiteral("未处理的 C++ 异常"), QString::fromUtf8(exception.what()));
    }

    result.passed = allPassed;
    return result;
}
