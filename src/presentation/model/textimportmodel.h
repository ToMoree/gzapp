#pragma once

#include "application/textpatternparser.h"
#include "presentation/model/patterneditormodel.h"

#include <QList>
#include <QString>

namespace gz::presentation {

enum class TextImportState
{
    Editing,
    Preview,
    Confirmed,
};

enum class TextImportOutcome
{
    Changed,
    PreviewReady,
    PreviewConfirmed,
    PreviewCancelled,
    Failed,
};

struct TextImportResult
{
    TextImportOutcome outcome = TextImportOutcome::Failed;
    QString error;

    [[nodiscard]] bool isSuccess() const noexcept
    {
        return outcome != TextImportOutcome::Failed;
    }
};

class TextImportModel
{
public:
    TextImportModel(application::TextPatternParser &parser,
                    PatternEditorModel &editor);

    [[nodiscard]] const QString &name() const noexcept;
    [[nodiscard]] const QString &rawText() const noexcept;
    [[nodiscard]] TextImportState state() const noexcept;
    [[nodiscard]] const QList<application::TextParseIssue> &issues() const noexcept;

    [[nodiscard]] TextImportResult setName(QString name);
    [[nodiscard]] TextImportResult setRawText(QString rawText);
    [[nodiscard]] TextImportResult parse();
    [[nodiscard]] TextImportResult confirmPreview();
    [[nodiscard]] TextImportResult cancelPreview();

private:
    [[nodiscard]] TextImportResult failed(QString error) const;
    void invalidatePreview();

    application::TextPatternParser &m_parser;
    PatternEditorModel &m_editor;
    QString m_name;
    QString m_rawText;
    TextImportState m_state = TextImportState::Editing;
    QList<application::TextParseIssue> m_issues;
};

} // namespace gz::presentation
