#include "presentation/viewmodel/patterneditorviewmodel.h"
#include "presentation/viewmodel/projectexecutionviewmodel.h"
#include "presentation/viewmodel/textimportviewmodel.h"

#include "application/patternservice.h"
#include "application/projectservice.h"
#include "application/textpatternparser.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/patternrepository.h"

#include <QSignalSpy>
#include <QtTest>

#include <optional>

using namespace gz;

namespace {

domain::Pattern readyPattern()
{
    domain::Pattern pattern;
    pattern.id = QStringLiteral("ready-pattern");
    pattern.name = QStringLiteral("测试图解");
    pattern.status = domain::PatternStatus::Ready;
    pattern.rounds = {{QStringLiteral("round-1"),
                       QStringLiteral("R1"),
                       QStringLiteral("R1 first second"),
                       {{QStringLiteral("step-1"), QStringLiteral("第一步"), 1},
                        {QStringLiteral("step-2"), QStringLiteral("第二步"), 1}}}};
    pattern.createdAt = 10;
    pattern.updatedAt = 10;
    return pattern;
}

class FakePatternRepository final : public database::PatternRepository
{
public:
    mutable QList<domain::Pattern> stored = {readyPattern()};
    mutable int saveCalls = 0;

    database::DatabaseWriteResult save(const domain::Pattern &pattern) const override
    {
        ++saveCalls;
        for (domain::Pattern &existing : stored) {
            if (existing.id == pattern.id) {
                existing = pattern;
                return database::DatabaseWriteResult::succeeded(1);
            }
        }
        stored.append(pattern);
        return database::DatabaseWriteResult::succeeded(1);
    }

    database::DatabaseValueResult<domain::Pattern> load(
            const QString &patternId) const override
    {
        for (const domain::Pattern &pattern : stored) {
            if (pattern.id == patternId) {
                return database::DatabaseValueResult<domain::Pattern>::succeeded(pattern);
            }
        }
        return database::DatabaseValueResult<domain::Pattern>::failed(
                database::DatabaseErrorCode::NotFound, QStringLiteral("not found"));
    }

    database::DatabaseValueResult<QList<domain::Pattern>> loadAll() const override
    {
        return database::DatabaseValueResult<QList<domain::Pattern>>::succeeded(stored);
    }

    database::DatabaseWriteResult remove(const QString &) const override
    {
        return database::DatabaseWriteResult::succeeded(1);
    }
};

class FakeProjectRepository final : public database::ActiveProjectRepository
{
public:
    mutable std::optional<domain::ActiveProject> stored;
    mutable bool failUpdate = false;

    database::DatabaseWriteResult create(
            const domain::ActiveProject &project) const override
    {
        stored = project;
        return database::DatabaseWriteResult::succeeded(1);
    }

    database::DatabaseValueResult<domain::ActiveProject> load() const override
    {
        if (!stored.has_value()) {
            return database::DatabaseValueResult<domain::ActiveProject>::failed(
                    database::DatabaseErrorCode::NotFound, QStringLiteral("not found"));
        }
        return database::DatabaseValueResult<domain::ActiveProject>::succeeded(*stored);
    }

    database::DatabaseWriteResult updateProgress(
            const QString &, const domain::ProjectProgress &, qint64) const override
    {
        return database::DatabaseWriteResult::failed(
                database::DatabaseErrorCode::Query, QStringLiteral("unexpected"));
    }

    database::DatabaseWriteResult updateExecutionState(
            const domain::ActiveProject &project) const override
    {
        if (failUpdate) {
            return database::DatabaseWriteResult::failed(
                    database::DatabaseErrorCode::Query, QStringLiteral("save failed"));
        }
        stored = project;
        return database::DatabaseWriteResult::succeeded(1);
    }

    database::DatabaseWriteResult remove(const QString &) const override
    {
        stored.reset();
        return database::DatabaseWriteResult::succeeded(1);
    }
};

struct Fixture
{
    qint64 now = 100;
    int editorId = 0;
    int parserId = 0;
    FakePatternRepository patternRepository;
    FakeProjectRepository projectRepository;
    application::PatternService patternService{
        patternRepository,
        [this] { return now; },
        [] { return QStringLiteral("new-pattern"); }};
    application::ProjectService projectService{
        patternRepository,
        projectRepository,
        [this] { return now; },
        [] { return QStringLiteral("project-1"); }};
    presentation::PatternEditorModel editorModel{
        patternService,
        [this] { return QStringLiteral("editor-%1").arg(++editorId); }};
    presentation::PatternEditorViewModel editorViewModel{editorModel};
    application::TextPatternParser parser{
        [this] { return QStringLiteral("parser-%1").arg(++parserId); }};
    presentation::TextImportModel textModel{parser, editorModel};
    presentation::TextImportViewModel textViewModel{textModel, editorViewModel};
    presentation::ProjectExecutionModel projectModel{projectService};
    presentation::ProjectExecutionViewModel projectViewModel{
        projectModel, [this] { return now; }};
};

} // namespace

class WorkflowViewModelTest final : public QObject
{
    Q_OBJECT

private slots:
    void patternEditorPublishesStructureValidationAndSaveState();
    void textImportPublishesIssuesAndSharesEditorPreview();
    void projectExecutionPublishesPositionTimingAndCompletion();
    void projectExecutionFailureKeepsPublishedPosition();
};

void WorkflowViewModelTest::patternEditorPublishesStructureValidationAndSaveState()
{
    Fixture fixture;
    QSignalSpy nameSpy(&fixture.editorViewModel,
                       &presentation::PatternEditorViewModel::nameChanged);
    QSignalSpy countSpy(&fixture.editorViewModel,
                        &presentation::PatternEditorViewModel::roundCountChanged);

    QVERIFY(fixture.editorViewModel.createNew());
    QVERIFY(fixture.editorViewModel.changeName(QStringLiteral("新图解")));
    QVERIFY(fixture.editorViewModel.addRound(QStringLiteral("R1"),
                                             QStringLiteral("R1 短针")));
    QVERIFY(fixture.editorViewModel.addStep(0, QStringLiteral("短针"), 2));

    QCOMPARE(nameSpy.count(), 1);
    QCOMPARE(countSpy.count(), 1);
    QCOMPARE(fixture.editorViewModel.roundCount(), 1);
    QVERIFY(fixture.editorViewModel.canSaveDraft());
    QVERIFY(fixture.editorViewModel.canSaveReady());
    const QModelIndex round = fixture.editorViewModel.rounds()->index(0, 0);
    const QVariantList steps = round.data(
            presentation::PatternStructureListModel::StepsRole).toList();
    QCOMPARE(steps.first().toMap().value(QStringLiteral("repeatTotal")).toInt(), 2);

    QVERIFY(fixture.editorViewModel.saveDraft());
    QCOMPARE(fixture.editorViewModel.patternId(), QStringLiteral("new-pattern"));
    QVERIFY(!fixture.editorViewModel.isDirty());
    QCOMPARE(fixture.patternRepository.saveCalls, 1);

    QVERIFY(!fixture.editorViewModel.updateStep(0, 0, QStringLiteral("短针"), 0));
    QVERIFY(!fixture.editorViewModel.errorMessage().isEmpty());
    QCOMPARE(fixture.editorViewModel.rounds()
                     ->index(0, 0)
                     .data(presentation::PatternStructureListModel::StepsRole)
                     .toList()
                     .first()
                     .toMap()
                     .value(QStringLiteral("repeatTotal"))
                     .toInt(),
             2);
}

void WorkflowViewModelTest::textImportPublishesIssuesAndSharesEditorPreview()
{
    Fixture fixture;
    QSignalSpy stateSpy(&fixture.textViewModel,
                        &presentation::TextImportViewModel::stateChanged);
    QSignalSpy issueCountSpy(&fixture.textViewModel,
                             &presentation::TextImportViewModel::issueCountChanged);
    QVERIFY(fixture.textViewModel.changeName(QStringLiteral("导入图解")));
    QVERIFY(fixture.textViewModel.changeRawText(
            QStringLiteral("R2 first R2 duplicate R1 descending")));

    QVERIFY(fixture.textViewModel.parse());

    QCOMPARE(fixture.textViewModel.state(),
             presentation::TextImportViewModel::State::Preview);
    QCOMPARE(fixture.textViewModel.issueCount(), 2);
    QCOMPARE(fixture.editorViewModel.roundCount(), 3);
    const QVariantList firstSteps = fixture.editorViewModel.rounds()
            ->index(0, 0)
            .data(presentation::PatternStructureListModel::StepsRole)
            .toList();
    QVERIFY(!firstSteps.first().toMap().value(
            QStringLiteral("formatValid")).toBool());
    QCOMPARE(fixture.patternRepository.saveCalls, 0);
    QVERIFY(fixture.textViewModel.confirmPreview());
    QCOMPARE(fixture.textViewModel.state(),
             presentation::TextImportViewModel::State::Confirmed);
    QCOMPARE(fixture.patternRepository.saveCalls, 0);

    QVERIFY(fixture.textViewModel.cancelPreview());
    QCOMPARE(fixture.textViewModel.state(),
             presentation::TextImportViewModel::State::Editing);
    QCOMPARE(fixture.textViewModel.rawText(),
             QStringLiteral("R2 first R2 duplicate R1 descending"));
    QCOMPARE(fixture.editorViewModel.roundCount(), 0);
    QCOMPARE(stateSpy.count(), 3);
    QCOMPARE(issueCountSpy.count(), 2);
}

void WorkflowViewModelTest::projectExecutionPublishesPositionTimingAndCompletion()
{
    Fixture fixture;
    QVERIFY(fixture.projectModel.start(QStringLiteral("ready-pattern")).isSuccess());
    QSignalSpy projectSpy(&fixture.projectViewModel,
                          &presentation::ProjectExecutionViewModel::projectChanged);
    QSignalSpy positionSpy(&fixture.projectViewModel,
                           &presentation::ProjectExecutionViewModel::positionChanged);
    QVERIFY(fixture.projectViewModel.load());
    QCOMPARE(fixture.projectViewModel.patternName(), QStringLiteral("测试图解"));
    QCOMPARE(fixture.projectViewModel.currentInstruction(), QStringLiteral("第一步"));
    QVERIFY(fixture.projectViewModel.timingRunning());

    fixture.now = 600;
    QVERIFY(QMetaObject::invokeMethod(&fixture.projectViewModel,
                                      "refreshElapsedTime"));
    QCOMPARE(fixture.projectViewModel.currentElapsedMs(), 500);
    QVERIFY(fixture.projectViewModel.pauseTiming());
    QVERIFY(!fixture.projectViewModel.timingRunning());
    fixture.now = 700;
    QVERIFY(fixture.projectViewModel.resumeTiming());
    fixture.now = 800;
    QVERIFY(fixture.projectViewModel.jumpTo(0, 1));
    QCOMPARE(fixture.projectViewModel.currentInstruction(), QStringLiteral("第二步"));
    QVERIFY(fixture.projectViewModel.canMovePrevious());
    fixture.now = 900;
    QVERIFY(fixture.projectViewModel.movePrevious());
    QCOMPARE(fixture.projectViewModel.currentInstruction(), QStringLiteral("第一步"));
    fixture.now = 1000;
    QVERIFY(fixture.projectViewModel.moveNext());
    QCOMPARE(fixture.projectViewModel.currentInstruction(), QStringLiteral("第二步"));
    QVERIFY(fixture.projectViewModel.moveNext());
    QVERIFY(fixture.projectViewModel.completionRequired());
    QVERIFY(fixture.projectViewModel.finish());
    QVERIFY(!fixture.projectViewModel.hasProject());
    QVERIFY(!fixture.projectViewModel.completionRequired());
    QCOMPARE(projectSpy.count(), 2);
    QVERIFY(positionSpy.count() >= 4);
}

void WorkflowViewModelTest::projectExecutionFailureKeepsPublishedPosition()
{
    Fixture fixture;
    QVERIFY(fixture.projectModel.start(QStringLiteral("ready-pattern")).isSuccess());
    QVERIFY(fixture.projectViewModel.load());
    fixture.projectRepository.failUpdate = true;
    fixture.now = 200;
    QSignalSpy positionSpy(&fixture.projectViewModel,
                           &presentation::ProjectExecutionViewModel::positionChanged);
    QSignalSpy errorSpy(&fixture.projectViewModel,
                        &presentation::ProjectExecutionViewModel::errorMessageChanged);

    QVERIFY(!fixture.projectViewModel.moveNext());

    QCOMPARE(fixture.projectViewModel.currentInstruction(), QStringLiteral("第一步"));
    QVERIFY(!fixture.projectViewModel.errorMessage().isEmpty());
    QCOMPARE(positionSpy.count(), 0);
    QCOMPARE(errorSpy.count(), 1);
}

QTEST_GUILESS_MAIN(WorkflowViewModelTest)

#include "workflowviewmodeltest.moc"
