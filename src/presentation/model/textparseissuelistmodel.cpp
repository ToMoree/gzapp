#include "presentation/model/textparseissuelistmodel.h"

#include <utility>

namespace gz::presentation {
namespace {

QString issueMessage(const application::TextParseIssue &issue)
{
    using enum application::TextParseIssueCode;
    switch (issue.code) {
    case EmptyInput:
        return TextParseIssueListModel::tr("请先粘贴文字图解。");
    case NoRoundMarker:
        return TextParseIssueListModel::tr("没有识别到有效的 R 圈号标记。");
    case DuplicateRoundNumber:
        return TextParseIssueListModel::tr("圈号 R%1 重复。").arg(issue.roundNumber);
    case NonIncreasingRoundNumber:
        return TextParseIssueListModel::tr("圈号 R%1 的顺序异常。").arg(issue.roundNumber);
    case InvalidRoundRange:
        return TextParseIssueListModel::tr("从 R%1 开始的圈号范围无效或过大。").arg(
                issue.roundNumber);
    case EmptyRoundContent:
        return TextParseIssueListModel::tr("圈号 R%1 没有内容。").arg(issue.roundNumber);
    case IdentifierGenerationFailed:
        return TextParseIssueListModel::tr("无法为候选内容生成唯一标识。");
    }
    return {};
}

} // namespace

TextParseIssueListModel::TextParseIssueListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int TextParseIssueListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_issues.size());
}

QVariant TextParseIssueListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
            || static_cast<qsizetype>(index.row()) >= m_issues.size()) {
        return {};
    }
    const application::TextParseIssue &issue = m_issues.at(index.row());
    switch (role) {
    case CodeRole:
        return static_cast<int>(issue.code);
    case MessageRole:
    case Qt::DisplayRole:
        return issueMessage(issue);
    case RoundNumberRole:
        return issue.roundNumber;
    case OffsetRole:
        return issue.offset;
    default:
        return {};
    }
}

QHash<int, QByteArray> TextParseIssueListModel::roleNames() const
{
    return {
        {CodeRole, QByteArrayLiteral("code")},
        {MessageRole, QByteArrayLiteral("message")},
        {RoundNumberRole, QByteArrayLiteral("roundNumber")},
        {OffsetRole, QByteArrayLiteral("offset")},
    };
}

bool TextParseIssueListModel::replaceIssues(
        QList<application::TextParseIssue> issues)
{
    if (m_issues == issues) return false;
    beginResetModel();
    m_issues = std::move(issues);
    endResetModel();
    return true;
}

} // namespace gz::presentation
