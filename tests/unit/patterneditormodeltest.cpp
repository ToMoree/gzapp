#include "presentation/model/patterneditormodel.h"

#include "database/sp_call/patternrepository.h"

#include <QtTest>

#include <optional>

using gz::application::PatternService;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseValueResult;
using gz::database::DatabaseWriteResult;
using gz::database::PatternRepository;
using gz::domain::Pattern;
using gz::domain::PatternStatus;
using gz::domain::ValidationErrorCode;
using gz::presentation::PatternEditorModel;
using gz::presentation::PatternEditorOutcome;

namespace {

Pattern storedPattern()
{
    Pattern value;
    value.id = QStringLiteral("stored-pattern");
    value.name = QStringLiteral("已保存图解");
    value.status = PatternStatus::Ready;
    value.rounds = {{QStringLiteral("stored-round"),
                     QStringLiteral("R1"),
                     QStringLiteral("R1"),
                     {{QStringLiteral("stored-step"), QStringLiteral("短针"), 2}}}};
    value.createdAt = 100;
    value.updatedAt = 200;
    return value;
}

class FakePatternRepository final : public PatternRepository
{
public:
    mutable std::optional<Pattern> stored = storedPattern();
    mutable DatabaseWriteResult nextSave = DatabaseWriteResult::succeeded(1);
    mutable std::optional<DatabaseErrorCode> loadFailure;
    mutable int saveCalls = 0;

    DatabaseWriteResult save(const Pattern &pattern) const override
    {
        ++saveCalls;
        if (nextSave.success) {
            stored = pattern;
        }
        return nextSave;
    }

    DatabaseValueResult<Pattern> load(const QString &patternId) const override
    {
        if (loadFailure.has_value()) {
            return DatabaseValueResult<Pattern>::failed(*loadFailure,
                                                        QStringLiteral("load failed"));
        }
        if (!stored.has_value() || stored->id != patternId) {
            return DatabaseValueResult<Pattern>::failed(DatabaseErrorCode::NotFound,
                                                        QStringLiteral("not found"));
        }
        return DatabaseValueResult<Pattern>::succeeded(*stored);
    }

    DatabaseValueResult<QList<Pattern>> loadAll() const override
    {
        return DatabaseValueResult<QList<Pattern>>::succeeded(
                stored.has_value() ? QList<Pattern>{*stored} : QList<Pattern>{});
    }

    DatabaseWriteResult remove(const QString &patternId) const override
    {
        if (!stored.has_value() || stored->id != patternId) {
            return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                               QStringLiteral("not found"));
        }
        stored.reset();
        return DatabaseWriteResult::succeeded(1);
    }
};

struct ModelFixture
{
    QStringList editorIds = {
        QStringLiteral("round-1"),
        QStringLiteral("step-1"),
        QStringLiteral("step-2"),
        QStringLiteral("round-2"),
        QStringLiteral("step-3"),
    };
    int editorIdIndex = 0;
    FakePatternRepository repository;
    PatternService service{repository,
                           [] { return 500; },
                           [] { return QStringLiteral("generated-pattern"); }};
    PatternEditorModel model{service, [this] {
                                 return editorIdIndex < editorIds.size()
                                         ? editorIds.at(editorIdIndex++) : QString{};
                             }};
};

void buildMinimumPattern(PatternEditorModel &model)
{
    QVERIFY(model.newPattern().isSuccess());
    QVERIFY(model.setName(QStringLiteral("新图解")).isSuccess());
    QVERIFY(model.addRound(QStringLiteral("R1"), QStringLiteral("R1: 短针")).isSuccess());
    QVERIFY(model.addStep(0, QStringLiteral("短针"), 2).isSuccess());
}

} // namespace

class PatternEditorModelTest final : public QObject
{
    Q_OBJECT

private slots:
    void newPatternSupportsRoundAndStepEditing();
    void invalidEditKeepsExistingContent();
    void saveDraftAssignsIdentityAndTimestamps();
    void saveReadyReturnsCompleteValidationIssues();
    void saveFailureKeepsUnsavedEditorState();
    void loadFailureKeepsCurrentEditorState();
};

void PatternEditorModelTest::newPatternSupportsRoundAndStepEditing()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.newPattern().isSuccess());
    QVERIFY(fixture.model.setName(QStringLiteral("手工图解")).isSuccess());
    QVERIFY(fixture.model.setRawText(QStringLiteral("原始文字")).isSuccess());
    QVERIFY(fixture.model.setHookSize(QStringLiteral("3.5mm")).isSuccess());
    QVERIFY(fixture.model.setYarnName(QStringLiteral("棉线")).isSuccess());
    QVERIFY(fixture.model.setYarnColors({QStringLiteral("#D9CBB6")} ).isSuccess());
    QVERIFY(fixture.model.setNotes(QStringLiteral("测试备注")).isSuccess());
    QVERIFY(fixture.model.addRound(QStringLiteral("R1"), QStringLiteral("第一圈")).isSuccess());
    QVERIFY(fixture.model.addStep(0, QStringLiteral("短针"), 2).isSuccess());
    QVERIFY(fixture.model.addStep(0, QStringLiteral("加针"), 1).isSuccess());
    QVERIFY(fixture.model.moveStep(0, 1, 0).isSuccess());
    QVERIFY(fixture.model.updateStep(0, 0, QStringLiteral("加针修改"), 3).isSuccess());
    QVERIFY(fixture.model.addRound(QStringLiteral("R2"), QStringLiteral("第二圈")).isSuccess());
    QVERIFY(fixture.model.addStep(1, QStringLiteral("短针一圈"), 1).isSuccess());
    QVERIFY(fixture.model.moveRound(1, 0).isSuccess());

    const Pattern *pattern = fixture.model.pattern();
    QVERIFY(pattern != nullptr);
    QCOMPARE(pattern->name, QStringLiteral("手工图解"));
    QCOMPARE(pattern->rawText, QStringLiteral("原始文字"));
    QCOMPARE(pattern->hookSize, QStringLiteral("3.5mm"));
    QCOMPARE(pattern->yarnName, QStringLiteral("棉线"));
    QCOMPARE(pattern->yarnColors, QStringList{QStringLiteral("#D9CBB6")});
    QCOMPARE(pattern->notes, QStringLiteral("测试备注"));
    QCOMPARE(pattern->rounds.at(0).id, QStringLiteral("round-2"));
    QCOMPARE(pattern->rounds.at(1).steps.at(0).id, QStringLiteral("step-2"));
    QCOMPARE(pattern->rounds.at(1).steps.at(0).instruction, QStringLiteral("加针修改"));
    QCOMPARE(pattern->rounds.at(1).steps.at(0).repeatTotal, 3);
    QVERIFY(fixture.model.isDirty());

    QVERIFY(fixture.model.removeStep(1, 1).isSuccess());
    QVERIFY(fixture.model.removeRound(0).isSuccess());
    QCOMPARE(fixture.model.pattern()->rounds.size(), 1);
    QCOMPARE(fixture.model.pattern()->rounds.first().steps.size(), 1);
}

void PatternEditorModelTest::invalidEditKeepsExistingContent()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.newPattern().isSuccess());

    const auto missingRound = fixture.model.addStep(0, QStringLiteral("短针"), 1);
    QVERIFY(!missingRound.isSuccess());
    QVERIFY(!fixture.model.isDirty());

    QVERIFY(fixture.model.addRound(QStringLiteral("R1")).isSuccess());
    const auto invalidRepeat = fixture.model.addStep(0, QStringLiteral("短针"), 0);
    QVERIFY(!invalidRepeat.isSuccess());
    QCOMPARE(invalidRepeat.error.code, DatabaseErrorCode::InvalidData);
    QVERIFY(fixture.model.pattern()->rounds.first().steps.isEmpty());
}

void PatternEditorModelTest::saveDraftAssignsIdentityAndTimestamps()
{
    ModelFixture fixture;
    fixture.repository.stored.reset();
    buildMinimumPattern(fixture.model);

    const auto result = fixture.model.saveDraft();

    QVERIFY(result.isSuccess());
    QCOMPARE(result.outcome, PatternEditorOutcome::Saved);
    QCOMPARE(fixture.model.pattern()->id, QStringLiteral("generated-pattern"));
    QCOMPARE(fixture.model.pattern()->status, PatternStatus::Draft);
    QCOMPARE(fixture.model.pattern()->createdAt, 500);
    QCOMPARE(fixture.model.pattern()->updatedAt, 500);
    QVERIFY(!fixture.model.isDirty());
    QCOMPARE(fixture.repository.saveCalls, 1);
}

void PatternEditorModelTest::saveReadyReturnsCompleteValidationIssues()
{
    ModelFixture fixture;
    fixture.repository.stored.reset();
    buildMinimumPattern(fixture.model);
    QVERIFY(fixture.model.saveDraft().isSuccess());
    QVERIFY(fixture.model.addRound(QStringLiteral("R2")).isSuccess());

    const auto result = fixture.model.saveReady();

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error.code, DatabaseErrorCode::InvalidData);
    QVERIFY(result.validation.contains(ValidationErrorCode::RoundHasNoSteps));
    QCOMPARE(fixture.repository.saveCalls, 1);
    QCOMPARE(fixture.model.pattern()->status, PatternStatus::Draft);
    QVERIFY(fixture.model.isDirty());
}

void PatternEditorModelTest::saveFailureKeepsUnsavedEditorState()
{
    ModelFixture fixture;
    fixture.repository.stored.reset();
    buildMinimumPattern(fixture.model);
    fixture.repository.nextSave = DatabaseWriteResult::failed(
            DatabaseErrorCode::Query, QStringLiteral("write failed"));

    const auto result = fixture.model.saveReady();

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error.code, DatabaseErrorCode::Query);
    QVERIFY(fixture.model.pattern()->id.isEmpty());
    QCOMPARE(fixture.model.pattern()->createdAt, 0);
    QCOMPARE(fixture.model.pattern()->status, PatternStatus::Draft);
    QCOMPARE(fixture.model.pattern()->name, QStringLiteral("新图解"));
    QVERIFY(fixture.model.isDirty());
}

void PatternEditorModelTest::loadFailureKeepsCurrentEditorState()
{
    ModelFixture fixture;
    QVERIFY(fixture.model.load(QStringLiteral("stored-pattern")).isSuccess());
    QVERIFY(fixture.model.setName(QStringLiteral("本地未保存名称")).isSuccess());
    fixture.repository.loadFailure = DatabaseErrorCode::Query;

    const auto result = fixture.model.load(QStringLiteral("other-pattern"));

    QVERIFY(!result.isSuccess());
    QCOMPARE(result.error.code, DatabaseErrorCode::Query);
    QCOMPARE(fixture.model.pattern()->id, QStringLiteral("stored-pattern"));
    QCOMPARE(fixture.model.pattern()->name, QStringLiteral("本地未保存名称"));
    QVERIFY(fixture.model.isDirty());
}

QTEST_GUILESS_MAIN(PatternEditorModelTest)

#include "patterneditormodeltest.moc"
