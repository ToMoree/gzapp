#pragma once

#include "application/completionhistoryservice.h"
#include "presentation/viewmodel/completionsummarylistmodel.h"

#include <QAbstractItemModel>
#include <QObject>

namespace gz::presentation {

class CompletionHistoryViewModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY historyChanged FINAL)
    Q_PROPERTY(QAbstractItemModel *summaries READ summaries CONSTANT FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)

public:
    explicit CompletionHistoryViewModel(application::CompletionHistoryService &service,
                                        QObject *parent = nullptr);
    [[nodiscard]] int count() const noexcept;
    [[nodiscard]] QAbstractItemModel *summaries() noexcept;
    [[nodiscard]] QString errorMessage() const;
    Q_INVOKABLE bool load(const QString &patternId);

signals:
    void historyChanged();
    void errorMessageChanged();

private:
    application::CompletionHistoryService &m_service;
    CompletionSummaryListModel m_summaries;
    QString m_errorMessage;
};

} // namespace gz::presentation
