#include "presentation/viewmodel/textimportviewmodel.h"

#include <utility>

namespace gz::presentation {
namespace {

TextImportViewModel::State viewState(TextImportState state)
{
    switch (state) {
    case TextImportState::Editing:
        return TextImportViewModel::State::Editing;
    case TextImportState::Preview:
        return TextImportViewModel::State::Preview;
    case TextImportState::Confirmed:
        return TextImportViewModel::State::Confirmed;
    }
    return TextImportViewModel::State::Editing;
}

} // namespace

TextImportViewModel::TextImportViewModel(TextImportModel &model,
                                         PatternEditorViewModel &editor,
                                         QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_editor(editor)
    , m_issues(this)
{
    refresh();
}

QString TextImportViewModel::name() const
{
    return m_name;
}

QString TextImportViewModel::rawText() const
{
    return m_rawText;
}

TextImportViewModel::State TextImportViewModel::state() const noexcept
{
    return m_state;
}

bool TextImportViewModel::hasPreview() const noexcept
{
    return m_state != State::Editing;
}

int TextImportViewModel::issueCount() const noexcept
{
    return m_issues.rowCount();
}

QAbstractItemModel *TextImportViewModel::issues() noexcept
{
    return &m_issues;
}

PatternEditorViewModel *TextImportViewModel::editor() noexcept
{
    return &m_editor;
}

QString TextImportViewModel::errorMessage() const
{
    return m_errorMessage;
}

bool TextImportViewModel::changeName(const QString &name)
{
    clearError();
    return applyResult(m_model.setName(name), tr("修改名称"), false);
}

bool TextImportViewModel::changeRawText(const QString &rawText)
{
    clearError();
    return applyResult(m_model.setRawText(rawText), tr("修改原文"), false);
}

bool TextImportViewModel::parse()
{
    clearError();
    const bool success = applyResult(m_model.parse(), tr("检查格式"), true);
    if (success) {
        m_editor.setFormatIssues(m_model.issues());
    }
    return success;
}

bool TextImportViewModel::confirmPreview()
{
    clearError();
    return applyResult(m_model.confirmPreview(), tr("确认预览"), false);
}

bool TextImportViewModel::cancelPreview()
{
    clearError();
    return applyResult(m_model.cancelPreview(), tr("取消预览"), true);
}

void TextImportViewModel::clearError()
{
    setErrorMessage({});
}

bool TextImportViewModel::applyResult(const TextImportResult &result,
                                      const QString &operationName,
                                      bool refreshEditor)
{
    refresh();
    if (!result.isSuccess()) {
        setErrorMessage(result.error.trimmed().isEmpty()
                                ? tr("%1失败。请检查输入。").arg(operationName)
                                : tr("%1失败：%2").arg(operationName, result.error));
        return false;
    }
    if (refreshEditor) m_editor.refresh();
    return true;
}

void TextImportViewModel::refresh()
{
    const QString name = m_model.name();
    const QString rawText = m_model.rawText();
    const State state = viewState(m_model.state());
    const int oldIssueCount = issueCount();
    const bool nameChangedValue = m_name != name;
    const bool rawTextChangedValue = m_rawText != rawText;
    const bool stateChangedValue = m_state != state;
    m_name = name;
    m_rawText = rawText;
    m_state = state;
    const bool issuesChangedValue = m_issues.replaceIssues(m_model.issues());
    if (nameChangedValue) emit nameChanged();
    if (rawTextChangedValue) emit rawTextChanged();
    if (stateChangedValue) emit stateChanged();
    if (issuesChangedValue && oldIssueCount != issueCount()) emit issueCountChanged();
}

void TextImportViewModel::setErrorMessage(QString errorMessage)
{
    if (m_errorMessage == errorMessage) return;
    m_errorMessage = std::move(errorMessage);
    emit errorMessageChanged();
}

} // namespace gz::presentation
