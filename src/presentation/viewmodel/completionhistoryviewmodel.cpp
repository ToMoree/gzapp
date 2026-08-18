#include "presentation/viewmodel/completionhistoryviewmodel.h"

namespace gz::presentation {

CompletionHistoryViewModel::CompletionHistoryViewModel(
    application::CompletionHistoryService &service, QObject *parent)
    : QObject(parent), m_service(service), m_summaries(this) {}

int CompletionHistoryViewModel::count() const noexcept { return m_summaries.rowCount(); }
QAbstractItemModel *CompletionHistoryViewModel::summaries() noexcept { return &m_summaries; }
QString CompletionHistoryViewModel::errorMessage() const { return m_errorMessage; }

bool CompletionHistoryViewModel::load(const QString &patternId)
{
    auto result = m_service.load(patternId);
    if (!result.isSuccess()) {
        m_errorMessage = result.error.message;
        emit errorMessageChanged();
        return false;
    }
    if (!m_errorMessage.isEmpty()) { m_errorMessage.clear(); emit errorMessageChanged(); }
    m_summaries.replaceItems(std::move(*result.value));
    emit historyChanged();
    return true;
}

} // namespace gz::presentation
