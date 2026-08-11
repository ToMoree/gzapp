#include "presentation/model/textimportmodel.h"

#include "database/sp_call/patternrepository.h"

#include <QtTest>
#include <QUuid>

#include <optional>

using gz::application::PatternService;
using gz::application::TextParseIssueCode;
using gz::application::TextPatternParser;
using gz::database::DatabaseErrorCode;
using gz::database::DatabaseValueResult;
using gz::database::DatabaseWriteResult;
using gz::database::PatternRepository;
using gz::domain::Pattern;
using gz::presentation::PatternEditorModel;
using gz::presentation::TextImportModel;
using gz::presentation::TextImportOutcome;
using gz::presentation::TextImportState;

namespace {

bool containsIssue(const QList<gz::application::TextParseIssue> &issues,
                   TextParseIssueCode code)
{
    for (const auto &issue : issues) {
        if (issue.code == code) {
            return true;
        }
    }
    return false;
}

class FakePatternRepository final : public PatternRepository
{
public:
    mutable int saveCalls = 0;

    DatabaseWriteResult save(const Pattern &) const override
    {
        ++saveCalls;
        return DatabaseWriteResult::succeeded(1);
    }

    DatabaseValueResult<Pattern> load(const QString &) const override
    {
        return DatabaseValueResult<Pattern>::failed(DatabaseErrorCode::NotFound,
                                                    QStringLiteral("not found"));
    }

    DatabaseValueResult<QList<Pattern>> loadAll() const override
    {
        return DatabaseValueResult<QList<Pattern>>::succeeded({});
    }

    DatabaseWriteResult remove(const QString &) const override
    {
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("not found"));
    }
};

struct Fixture
{
    int parserId = 0;
    int editorId = 0;
    FakePatternRepository repository;
    PatternService service{repository};
    PatternEditorModel editor{service, [this] {
                                  return QStringLiteral("editor-%1").arg(++editorId);
                              }};
    TextPatternParser parser{[this] {
        return QStringLiteral("parsed-%1").arg(++parserId);
    }};
    TextImportModel model{parser, editor};
};

} // namespace

class TextImportModelTest final : public QObject
{
    Q_OBJECT

private slots:
    void parserRecognizesSupportedMarkersAcrossOneLine();
    void parserExpandsChineseRoundRanges();
    void parserRecognizesEnglishRndMarkers();
    void parserRecognizesNumberedLinesWithoutPrefix();
    void parserJoinsOcrWrappedLinesAndRepairsCountDelimiter();
    void parserRejectsEmbeddedMarkerAndReportsOrderingProblems();
    void parserReportsEmptyAndMissingContent();
    void parserRejectsInvalidGeneratedIdentifiers();
    void previewIsEditableButNeverPersistsAutomatically();
    void failedReparseKeepsRawTextAndExistingEditorCandidate();
    void cancelKeepsInputAndClearsCandidate();
};

void TextImportModelTest::parserJoinsOcrWrappedLinesAndRepairsCountDelimiter()
{
    int id = 0;
    TextPatternParser parser([&id] { return QStringLiteral("id-%1").arg(++id); });
    const QString text = QStringLiteral(
            "R28: 36X\n"
            "R29 : 4X, (V,X)*3,12X, (V,X)*\n"
            "  3.8X\n"
            "R30: 42X");

    const auto result = parser.parse(text);

    QCOMPARE(result.rounds.size(), 3);
    QVERIFY(result.issues.isEmpty());
    QCOMPARE(result.rounds.at(1).label, QStringLiteral("R29"));
    QCOMPARE(result.rounds.at(1).steps.first().instruction,
             QStringLiteral("4X, (V,X)*3,12X, (V,X)*3,8X"));
    QCOMPARE(result.rounds.at(2).steps.first().instruction, QStringLiteral("42X"));
    QVERIFY(result.rounds.at(1).sourceText.contains(QStringLiteral("\n  3.8X")));
}

void TextImportModelTest::parserRecognizesSupportedMarkersAcrossOneLine()
{
    int id = 0;
    TextPatternParser parser([&id] { return QStringLiteral("id-%1").arg(++id); });
    const QString text = QStringLiteral("说明 R1: short R 2 medium r3")
            + QChar(0xFF1A) + QStringLiteral(" long");

    const auto result = parser.parse(text);

    QCOMPARE(result.rounds.size(), 3);
    QVERIFY(result.issues.isEmpty());
    QCOMPARE(result.rounds.at(0).label, QStringLiteral("R1"));
    QCOMPARE(result.rounds.at(0).steps.first().instruction, QStringLiteral("short"));
    QCOMPARE(result.rounds.at(1).steps.first().instruction, QStringLiteral("medium"));
    QCOMPARE(result.rounds.at(2).steps.first().instruction, QStringLiteral("long"));
    QCOMPARE(result.rounds.at(0).steps.first().repeatTotal, 1);
    QVERIFY(result.rounds.at(0).sourceText.startsWith(QStringLiteral("R1:")));
}

void TextImportModelTest::parserExpandsChineseRoundRanges()
{
    int id = 0;
    TextPatternParser parser([&id] { return QStringLiteral("id-%1").arg(++id); });
    const QString text = QStringLiteral(
            "R1：环起6X（6）\n"
            "R2：6V（12）\n"
            "R3：（X，V）×6（18）\n"
            "R4：（2X，V）×6（24）\n"
            "R5：（3X，V）×6（30）\n"
            "R6-R10：30X（30）\n"
            "R11：（3X，A）×6（24）\n"
            "R12：（2X，A）×6（18）\n"
            "R13：（X，A）×6（12），填充棉花\n"
            "R14：6A（6），断线收口");

    const auto result = parser.parse(text);

    QCOMPARE(result.rounds.size(), 14);
    QVERIFY(result.issues.isEmpty());
    QCOMPARE(result.rounds.at(0).label, QStringLiteral("R1"));
    QCOMPARE(result.rounds.at(5).label, QStringLiteral("R6"));
    QCOMPARE(result.rounds.at(9).label, QStringLiteral("R10"));
    QCOMPARE(result.rounds.at(10).label, QStringLiteral("R11"));
    for (int index = 5; index <= 9; ++index) {
        QCOMPARE(result.rounds.at(index).steps.first().instruction,
                 QStringLiteral("30X（30）"));
        QVERIFY(result.rounds.at(index).sourceText.startsWith(
                QStringLiteral("R6-R10：")));
    }
    QCOMPARE(result.rounds.at(12).steps.first().instruction,
             QStringLiteral("（X，A）×6（12），填充棉花"));
    QCOMPARE(result.rounds.at(13).steps.first().instruction,
             QStringLiteral("6A（6），断线收口"));
}

void TextImportModelTest::parserRecognizesEnglishRndMarkers()
{
    int id = 0;
    TextPatternParser parser([&id] { return QStringLiteral("id-%1").arg(++id); });
    const QString text = QStringLiteral(
            "Rnd1: MR 6sc (6)\n"
            "Rnd2: inc x6 (12)\n"
            "Rnd3: (sc, inc) x6 (18)\n"
            "Rnd4: (2sc, inc) x6 (24)\n"
            "Rnd5: (3sc, inc) x6 (30)\n"
            "Rnd6-8: sc around (30)\n"
            "Rnd9: (3sc, dec) x6 (24)\n"
            "Rnd10: (2sc, dec) x6 (18)");

    const auto result = parser.parse(text);

    QCOMPARE(result.rounds.size(), 10);
    QVERIFY(result.issues.isEmpty());
    QCOMPARE(result.rounds.at(0).label, QStringLiteral("R1"));
    QCOMPARE(result.rounds.at(5).label, QStringLiteral("R6"));
    QCOMPARE(result.rounds.at(7).label, QStringLiteral("R8"));
    QCOMPARE(result.rounds.at(9).label, QStringLiteral("R10"));
    QCOMPARE(result.rounds.at(6).steps.first().instruction,
             QStringLiteral("sc around (30)"));
}

void TextImportModelTest::parserRecognizesNumberedLinesWithoutPrefix()
{
    int id = 0;
    TextPatternParser parser([&id] { return QStringLiteral("id-%1").arg(++id); });
    const QString text = QStringLiteral(
            "1、环起6X（6）\n"
            "2、6V（12）\n"
            "3、（X，V）×6（18）\n"
            "4、（2X，V）×6（24）\n"
            "5、24X\n"
            "6、（3X，V）×6（30）\n"
            "7、30X\n"
            "8、（3X，A）×6（24）\n"
            "9、（2X，A）×6（18）\n"
            "10、6A（6）");

    const auto result = parser.parse(text);

    QCOMPARE(result.rounds.size(), 10);
    QVERIFY(result.issues.isEmpty());
    QCOMPARE(result.rounds.at(0).label, QStringLiteral("R1"));
    QCOMPARE(result.rounds.at(9).label, QStringLiteral("R10"));
    QCOMPARE(result.rounds.at(2).steps.first().instruction,
             QStringLiteral("（X，V）×6（18）"));
}

void TextImportModelTest::parserRejectsEmbeddedMarkerAndReportsOrderingProblems()
{
    int id = 0;
    TextPatternParser parser([&id] { return QStringLiteral("id-%1").arg(++id); });

    const auto embedded = parser.parse(QStringLiteral("ERROR1 crochetR2value R3 valid"));
    QCOMPARE(embedded.rounds.size(), 1);
    QCOMPARE(embedded.rounds.first().label, QStringLiteral("R3"));

    const auto abnormal = parser.parse(
            QStringLiteral("R2 first R2 duplicate R1 descending"));
    QCOMPARE(abnormal.rounds.size(), 3);
    QCOMPARE(abnormal.rounds.at(0).label, QStringLiteral("R2"));
    QCOMPARE(abnormal.rounds.at(1).label, QStringLiteral("R2"));
    QCOMPARE(abnormal.rounds.at(2).label, QStringLiteral("R1"));
    QVERIFY(containsIssue(abnormal.issues, TextParseIssueCode::DuplicateRoundNumber));
    QVERIFY(containsIssue(abnormal.issues,
                          TextParseIssueCode::NonIncreasingRoundNumber));

    const auto invalidRange = parser.parse(QStringLiteral("R10-R6 invalid"));
    QVERIFY(!invalidRange.hasCandidates());
    QVERIFY(containsIssue(invalidRange.issues,
                          TextParseIssueCode::InvalidRoundRange));
}

void TextImportModelTest::parserReportsEmptyAndMissingContent()
{
    TextPatternParser parser([] { return QUuid::createUuid().toString(); });

    const auto empty = parser.parse(QStringLiteral("  "));
    QVERIFY(!empty.hasCandidates());
    QVERIFY(containsIssue(empty.issues, TextParseIssueCode::EmptyInput));

    const auto missing = parser.parse(QStringLiteral("plain text only"));
    QVERIFY(!missing.hasCandidates());
    QVERIFY(containsIssue(missing.issues, TextParseIssueCode::NoRoundMarker));

    const auto emptyRound = parser.parse(QStringLiteral("R1: R2: content"));
    QCOMPARE(emptyRound.rounds.size(), 2);
    QVERIFY(containsIssue(emptyRound.issues, TextParseIssueCode::EmptyRoundContent));
}

void TextImportModelTest::parserRejectsInvalidGeneratedIdentifiers()
{
    TextPatternParser parser([] { return QStringLiteral("duplicate-id"); });

    const auto result = parser.parse(QStringLiteral("R1 content"));

    QVERIFY(!result.hasCandidates());
    QVERIFY(containsIssue(result.issues,
                          TextParseIssueCode::IdentifierGenerationFailed));
}

void TextImportModelTest::previewIsEditableButNeverPersistsAutomatically()
{
    Fixture fixture;
    QVERIFY(fixture.model.setName(QStringLiteral("Imported pattern")).isSuccess());
    QVERIFY(fixture.model.setRawText(QStringLiteral("R1 first R2 second")).isSuccess());

    const auto parsed = fixture.model.parse();

    QCOMPARE(parsed.outcome, TextImportOutcome::PreviewReady);
    QCOMPARE(fixture.model.state(), TextImportState::Preview);
    QCOMPARE(fixture.repository.saveCalls, 0);
    QVERIFY(fixture.editor.isDirty());
    QCOMPARE(fixture.editor.pattern()->name, QStringLiteral("Imported pattern"));
    QCOMPARE(fixture.editor.pattern()->rawText, QStringLiteral("R1 first R2 second"));
    QVERIFY(fixture.editor.updateStep(0, 0, QStringLiteral("edited"), 3).isSuccess());
    QVERIFY(fixture.editor.moveRound(1, 0).isSuccess());

    const auto confirmed = fixture.model.confirmPreview();
    QCOMPARE(confirmed.outcome, TextImportOutcome::PreviewConfirmed);
    QCOMPARE(fixture.model.state(), TextImportState::Confirmed);
    QCOMPARE(fixture.repository.saveCalls, 0);
}

void TextImportModelTest::failedReparseKeepsRawTextAndExistingEditorCandidate()
{
    Fixture fixture;
    QVERIFY(fixture.model.setRawText(QStringLiteral("R1 valid")).isSuccess());
    QVERIFY(fixture.model.parse().isSuccess());
    const QString existingId = fixture.editor.pattern()->rounds.first().id;

    QVERIFY(fixture.model.setRawText(QStringLiteral("plain raw text")).isSuccess());
    const auto result = fixture.model.parse();

    QVERIFY(!result.isSuccess());
    QCOMPARE(fixture.model.rawText(), QStringLiteral("plain raw text"));
    QCOMPARE(fixture.editor.pattern()->rounds.first().id, existingId);
    QVERIFY(containsIssue(fixture.model.issues(), TextParseIssueCode::NoRoundMarker));
}

void TextImportModelTest::cancelKeepsInputAndClearsCandidate()
{
    Fixture fixture;
    QVERIFY(fixture.model.setName(QStringLiteral("Name")).isSuccess());
    QVERIFY(fixture.model.setRawText(QStringLiteral("R1 content")).isSuccess());
    QVERIFY(fixture.model.parse().isSuccess());

    const auto cancelled = fixture.model.cancelPreview();

    QCOMPARE(cancelled.outcome, TextImportOutcome::PreviewCancelled);
    QCOMPARE(fixture.model.state(), TextImportState::Editing);
    QCOMPARE(fixture.model.name(), QStringLiteral("Name"));
    QCOMPARE(fixture.model.rawText(), QStringLiteral("R1 content"));
    QVERIFY(fixture.editor.pattern() != nullptr);
    QVERIFY(fixture.editor.pattern()->rounds.isEmpty());
    QVERIFY(!fixture.editor.isDirty());
    QCOMPARE(fixture.repository.saveCalls, 0);
}

QTEST_GUILESS_MAIN(TextImportModelTest)

#include "textimportmodeltest.moc"
