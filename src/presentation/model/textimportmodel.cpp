#include "presentation/model/textimportmodel.h"

#include <utility>

namespace gz::presentation {

TextImportModel::TextImportModel(application::TextPatternParser &parser,
                                 PatternEditorModel &editor)
    : m_parser(parser)
    , m_editor(editor)
{
}

const QString &TextImportModel::name() const noexcept
{
    return m_name;
}

const QString &TextImportModel::rawText() const noexcept
{
    return m_rawText;
}

TextImportState TextImportModel::state() const noexcept
{
    return m_state;
}

const QList<application::TextParseIssue> &TextImportModel::issues() const noexcept
{
    return m_issues;
}

TextImportResult TextImportModel::setName(QString name)
{
    m_name = std::move(name);
    invalidatePreview();
    return {TextImportOutcome::Changed, {}};
}

TextImportResult TextImportModel::setRawText(QString rawText)
{
    m_rawText = std::move(rawText);
    invalidatePreview();
    return {TextImportOutcome::Changed, {}};
}

TextImportResult TextImportModel::parse()
{
    application::TextPatternParseResult parsed = m_parser.parse(m_rawText);
    m_issues = parsed.issues;
    if (!parsed.hasCandidates()) {
        m_state = TextImportState::Editing;
        return failed(QStringLiteral("未生成可预览的候选结构"));
    }

    domain::Pattern draft;
    draft.name = m_name;
    draft.rawText = m_rawText;
    draft.rounds = std::move(parsed.rounds);
    const PatternEditorResult replaced = m_editor.replaceWithDraft(std::move(draft));
    if (!replaced.isSuccess()) {
        m_state = TextImportState::Editing;
        return failed(replaced.error.message);
    }

    m_state = TextImportState::Preview;
    return {TextImportOutcome::PreviewReady, {}};
}

TextImportResult TextImportModel::confirmPreview()
{
    if (m_state != TextImportState::Preview) {
        return failed(QStringLiteral("没有等待确认的文字解析预览"));
    }
    m_state = TextImportState::Confirmed;
    return {TextImportOutcome::PreviewConfirmed, {}};
}

TextImportResult TextImportModel::cancelPreview()
{
    if (m_state == TextImportState::Editing) {
        return failed(QStringLiteral("没有可取消的文字解析预览"));
    }
    const PatternEditorResult reset = m_editor.newPattern();
    if (!reset.isSuccess()) {
        return failed(reset.error.message);
    }
    m_state = TextImportState::Editing;
    m_issues.clear();
    return {TextImportOutcome::PreviewCancelled, {}};
}

TextImportResult TextImportModel::failed(QString error) const
{
    return {TextImportOutcome::Failed, std::move(error)};
}

void TextImportModel::invalidatePreview()
{
    m_state = TextImportState::Editing;
    m_issues.clear();
}

} // namespace gz::presentation
