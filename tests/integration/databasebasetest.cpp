#include "database/base/dbconnectionpool.h"
#include "database/base/deleter.h"
#include "database/base/inserter.h"
#include "database/base/query.h"
#include "database/base/selector.h"
#include "database/base/transactioncontext.h"
#include "database/base/updater.h"

#include <QTemporaryDir>
#include <QtTest>

using gz::database::DatabaseErrorCode;
using gz::database::TransactionContext;

namespace {

class ConnectionCleanup final
{
public:
    ~ConnectionCleanup()
    {
        DB_CNT_POOL->closeCurrentThreadConnections();
    }
};

void configureDatabase(const QString& path)
{
    DB_CNT_POOL->closeCurrentThreadConnections();
    DB_CNT_POOL->setConnectParameter({
        {QStringLiteral("db_type"), QStringLiteral("QSQLITE")},
        {QStringLiteral("db_name"), path},
    });
    DB_CNT_POOL->setAutocloseTimeout(60'000);
}

bool createSchema()
{
    Query query;
    const auto first = query.execute({QStringLiteral(
        "CREATE TABLE items("
        "id TEXT PRIMARY KEY,"
        "text_value TEXT UNIQUE NOT NULL,"
        "nullable_value TEXT NULL,"
        "blob_value BLOB NOT NULL)"), {}});
    const auto second = query.execute({QStringLiteral(
        "CREATE TABLE audit(id INTEGER PRIMARY KEY AUTOINCREMENT, note TEXT NOT NULL)"), {}});
    return first.success && second.success;
}

int countRows(const QString& table)
{
    Query query;
    const auto result = query.execute(
        {QStringLiteral("SELECT COUNT(*) AS row_count FROM %1").arg(table), {}});
    return result.success && !result.rows.isEmpty()
        ? result.rows.first().value(QStringLiteral("row_count")).toInt()
        : -1;
}

} // namespace

class DatabaseBaseTest final : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();
    void clauseProducesTemplateAndBindings();
    void unavailableConnectionReturnsStructuredError();
    void helpersPreserveSpecialValuesAndVariantPrimaryKey();
    void writeOperationsExposeRowsAffected();
    void transactionSharesConnectionAcrossTables();
    void transactionKeepsFirstErrorAndRollsBackEverything();
};

void DatabaseBaseTest::cleanup()
{
    DB_CNT_POOL->closeCurrentThreadConnections();
}

void DatabaseBaseTest::clauseProducesTemplateAndBindings()
{
    auto statement = std::move(OP::EQ(QStringLiteral("name"), QStringLiteral("O'Brien"))
                               && OP::IN(QStringLiteral("kind"), {1, 2}))
                         .statement();

    QCOMPARE(statement.sql,
             QStringLiteral("(\"name\" = ?) AND (\"kind\" IN (?,?))"));
    QCOMPARE(statement.bindings,
             QVariantList({QStringLiteral("O'Brien"), 1, 2}));

    auto nullStatement = OP::EQ(QStringLiteral("optional"), QVariant()).statement();
    QCOMPARE(nullStatement.sql, QStringLiteral("\"optional\" IS NULL"));
    QVERIFY(nullStatement.bindings.isEmpty());
}

void DatabaseBaseTest::unavailableConnectionReturnsStructuredError()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("missing/parent/database.sqlite")));

    Query query;
    const auto result = query.execute({QStringLiteral("SELECT 1"), {}});

    QVERIFY(!result.success);
    QCOMPARE(result.error.code, DatabaseErrorCode::Connection);
    QVERIFY(!result.error.message.isEmpty());
}

void DatabaseBaseTest::helpersPreserveSpecialValuesAndVariantPrimaryKey()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("special-values.sqlite")));
    QVERIFY(createSchema());

    const QString id = QStringLiteral("550e8400-e29b-41d4-a716-446655440000");
    const QString text = QStringLiteral("中文 O'Brien");
    const QByteArray blob = QByteArray::fromHex("000127ff80");

    Query insertQuery(QStringLiteral("items"), QStringLiteral("id"));
    const QList<QVariant> keys = std::move(insertQuery.insert({
        QStringLiteral("id"), QStringLiteral("text_value"),
        QStringLiteral("nullable_value"), QStringLiteral("blob_value")}))
                                      .values({id, text, QVariant(), blob})
                                      .perform();

    QVERIFY2(!insertQuery.hasError(), qPrintable(insertQuery.error().message));
    QCOMPARE(keys, QList<QVariant>({id}));

    Query selectQuery(QStringLiteral("items"), QStringLiteral("id"));
    const QVariantMap row = std::move(selectQuery.select()
                                          .where(OP::EQ(QStringLiteral("text_value"), text))
                                          .retType(Selector::RET_TYPE_MAP))
                                .perform()
                                .toMap();
    QVERIFY2(!selectQuery.hasError(), qPrintable(selectQuery.error().message));
    QCOMPARE(row.value(QStringLiteral("id")).toString(), id);
    QVERIFY(row.value(QStringLiteral("nullable_value")).isNull());
    QCOMPARE(row.value(QStringLiteral("blob_value")).toByteArray(), blob);

    const QVariantMap nullRow = std::move(selectQuery.select()
                                              .where(OP::EQ(QStringLiteral("nullable_value"),
                                                            QVariant()))
                                              .retType(Selector::RET_TYPE_MAP))
                                    .perform()
                                    .toMap();
    QCOMPARE(nullRow.value(QStringLiteral("id")).toString(), id);
}

void DatabaseBaseTest::writeOperationsExposeRowsAffected()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("rows-affected.sqlite")));
    QVERIFY(createSchema());

    Query query(QStringLiteral("items"), QStringLiteral("id"));
    const auto keys = std::move(query.insert({QStringLiteral("id"),
                                               QStringLiteral("text_value"),
                                               QStringLiteral("blob_value")}))
                          .values({QStringLiteral("id-1"), QStringLiteral("old"), QByteArray("x")})
                          .perform();
    QCOMPARE(keys.size(), 1);
    QCOMPARE(query.rowsAffected(), 1);

    const bool updated = std::move(query.update({{QStringLiteral("text_value"),
                                                   QStringLiteral("new")}})
                                       .where(OP::EQ(QStringLiteral("id"),
                                                     QStringLiteral("id-1"))))
                             .perform();
    QVERIFY(updated);
    QCOMPARE(query.rowsAffected(), 1);

    const bool deleted = query.delete_(OP::EQ(QStringLiteral("id"),
                                               QStringLiteral("id-1")))
                             .perform();
    QVERIFY(deleted);
    QCOMPARE(query.rowsAffected(), 1);
}

void DatabaseBaseTest::transactionSharesConnectionAcrossTables()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("multi-table.sqlite")));
    QVERIFY(createSchema());

    TransactionContext transaction;
    QVERIFY2(transaction.isActive(), qPrintable(transaction.error().message));
    Query items(transaction, QStringLiteral("items"), QStringLiteral("id"));
    Query audit(transaction, QStringLiteral("audit"), QStringLiteral("id"));

    const auto itemKeys = std::move(items.insert({QStringLiteral("id"),
                                                   QStringLiteral("text_value"),
                                                   QStringLiteral("blob_value")}))
                              .values({QStringLiteral("tx-id"), QStringLiteral("事务"),
                                       QByteArray("blob")})
                              .perform();
    const auto auditKeys = std::move(audit.insert({QStringLiteral("note")}))
                               .values({QStringLiteral("same connection")})
                               .perform();
    QCOMPARE(itemKeys.size(), 1);
    QCOMPARE(auditKeys.size(), 1);

    const auto committed = transaction.commit();
    QVERIFY2(committed.success, qPrintable(committed.error.message));
    QCOMPARE(countRows(QStringLiteral("items")), 1);
    QCOMPARE(countRows(QStringLiteral("audit")), 1);
}

void DatabaseBaseTest::transactionKeepsFirstErrorAndRollsBackEverything()
{
    QTemporaryDir directory;
    ConnectionCleanup connectionCleanup;
    QVERIFY(directory.isValid());
    configureDatabase(directory.filePath(QStringLiteral("sticky-error.sqlite")));
    QVERIFY(createSchema());

    TransactionContext transaction;
    Query items(transaction, QStringLiteral("items"), QStringLiteral("id"));
    Query audit(transaction, QStringLiteral("audit"), QStringLiteral("id"));

    const auto first = items.execute({QStringLiteral(
        "INSERT INTO items(id, text_value, blob_value) VALUES(?, ?, ?)"),
                                      {QStringLiteral("first"), QStringLiteral("duplicate"),
                                       QByteArray("a")}});
    QVERIFY(first.success);

    const auto failure = items.execute({QStringLiteral(
        "INSERT INTO items(id, text_value, blob_value) VALUES(?, ?, ?)"),
                                        {QStringLiteral("second"), QStringLiteral("duplicate"),
                                         QByteArray("b")}});
    QVERIFY(!failure.success);
    QCOMPARE(failure.error.code, DatabaseErrorCode::Query);
    const QString firstErrorMessage = failure.error.message;

    const auto blocked = audit.execute({QStringLiteral("INSERT INTO audit(note) VALUES(?)"),
                                        {QStringLiteral("must not execute")}});
    QVERIFY(!blocked.success);
    QCOMPARE(blocked.error.message, firstErrorMessage);
    QCOMPARE(transaction.error().message, firstErrorMessage);

    const auto committed = transaction.commit();
    QVERIFY(!committed.success);
    QCOMPARE(committed.error.message, firstErrorMessage);
    QCOMPARE(countRows(QStringLiteral("items")), 0);
    QCOMPARE(countRows(QStringLiteral("audit")), 0);
}

QTEST_GUILESS_MAIN(DatabaseBaseTest)

#include "databasebasetest.moc"
