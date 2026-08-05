#include "domain/patternsnapshotjson.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

using gz::domain::PatternSnapshot;
using gz::domain::PatternSnapshotJson;
using gz::domain::SnapshotJsonError;
using gz::domain::SnapshotJsonResult;

namespace {

PatternSnapshot validSnapshot()
{
    PatternSnapshot snapshot;
    snapshot.patternId = QStringLiteral("pattern-1");
    snapshot.name = QStringLiteral("小熊");
    snapshot.rounds = {
            {QStringLiteral("round-1"),
             QStringLiteral("R1"),
             QStringLiteral("R1: 环起 6X"),
             {{QStringLiteral("step-1"), QStringLiteral("环起 6X"), 2}}},
    };
    snapshot.imageCards = {
            {QStringLiteral("card-1"), QStringLiteral("asset-1"), 1'700'000'000'000},
    };
    return snapshot;
}

} // namespace

class PatternSnapshotJsonTest : public QObject
{
    Q_OBJECT

private slots:
    void roundTripPreservesSnapshot();
    void malformedJsonIsRejected();
    void unsupportedVersionIsRejected();
    void wrongFieldTypeIsRejected();
    void invalidExecutableSnapshotIsRejected();
};

void PatternSnapshotJsonTest::roundTripPreservesSnapshot()
{
    const PatternSnapshot expected = validSnapshot();

    const QString json = PatternSnapshotJson::serialize(expected);
    const SnapshotJsonResult result = PatternSnapshotJson::deserialize(json);

    QVERIFY(result.isSuccess());
    QCOMPARE(*result.snapshot, expected);
    QCOMPARE(QJsonDocument::fromJson(json.toUtf8()).object().value(QStringLiteral("schemaVersion"))
                     .toInt(),
             PatternSnapshot::kCurrentSchemaVersion);
}

void PatternSnapshotJsonTest::malformedJsonIsRejected()
{
    const SnapshotJsonResult result = PatternSnapshotJson::deserialize(QStringLiteral("{"));

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error, SnapshotJsonError::InvalidJson);
}

void PatternSnapshotJsonTest::unsupportedVersionIsRejected()
{
    QString json = PatternSnapshotJson::serialize(validSnapshot());
    QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
    root.insert(QStringLiteral("schemaVersion"), 2);

    const SnapshotJsonResult result = PatternSnapshotJson::deserialize(
            QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact)));

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error, SnapshotJsonError::UnsupportedSchemaVersion);
}

void PatternSnapshotJsonTest::wrongFieldTypeIsRejected()
{
    QString json = PatternSnapshotJson::serialize(validSnapshot());
    QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
    QJsonObject pattern = root.value(QStringLiteral("pattern")).toObject();
    pattern.insert(QStringLiteral("rounds"), QStringLiteral("not-an-array"));
    root.insert(QStringLiteral("pattern"), pattern);

    const SnapshotJsonResult result = PatternSnapshotJson::deserialize(
            QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact)));

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error, SnapshotJsonError::InvalidFieldType);
    QCOMPARE(result.detail, QStringLiteral("pattern.rounds"));
}

void PatternSnapshotJsonTest::invalidExecutableSnapshotIsRejected()
{
    PatternSnapshot snapshot = validSnapshot();
    snapshot.rounds[0].steps.clear();

    const SnapshotJsonResult result =
            PatternSnapshotJson::deserialize(PatternSnapshotJson::serialize(snapshot));

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error, SnapshotJsonError::InvalidSnapshot);
}

QTEST_APPLESS_MAIN(PatternSnapshotJsonTest)

#include "patternsnapshotjsontest.moc"
