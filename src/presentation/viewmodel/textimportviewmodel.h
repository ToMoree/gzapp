#pragma once

#include "presentation/model/textimportmodel.h"
#include "presentation/model/textparseissuelistmodel.h"
#include "presentation/viewmodel/patterneditorviewmodel.h"

#include <QAbstractItemModel>
#include <QObject>

namespace gz::presentation {

class TextImportViewModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString name READ name NOTIFY nameChanged FINAL)
    Q_PROPERTY(QString rawText READ rawText NOTIFY rawTextChanged FINAL)
    Q_PROPERTY(State state READ state NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool hasPreview READ hasPreview NOTIFY stateChanged FINAL)
    Q_PROPERTY(int issueCount READ issueCount NOTIFY issueCountChanged FINAL)
    Q_PROPERTY(QAbstractItemModel *issues READ issues CONSTANT FINAL)
    Q_PROPERTY(PatternEditorViewModel *editor READ editor CONSTANT FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)

public:
    enum class State
    {
        Editing,
        Preview,
        Confirmed,
    };
    Q_ENUM(State)

    TextImportViewModel(TextImportModel &model,
                        PatternEditorViewModel &editor,
                        QObject *parent = nullptr);

    [[nodiscard]] QString name() const;
    [[nodiscard]] QString rawText() const;
    [[nodiscard]] State state() const noexcept;
    [[nodiscard]] bool hasPreview() const noexcept;
    [[nodiscard]] int issueCount() const noexcept;
    [[nodiscard]] QAbstractItemModel *issues() noexcept;
    [[nodiscard]] PatternEditorViewModel *editor() noexcept;
    [[nodiscard]] QString errorMessage() const;

    Q_INVOKABLE bool changeName(const QString &name);
    Q_INVOKABLE bool changeRawText(const QString &rawText);
    Q_INVOKABLE bool parse();
    Q_INVOKABLE bool confirmPreview();
    Q_INVOKABLE bool cancelPreview();
    Q_INVOKABLE void clearError();

signals:
    void nameChanged();
    void rawTextChanged();
    void stateChanged();
    void issueCountChanged();
    void errorMessageChanged();

private:
    [[nodiscard]] bool applyResult(const TextImportResult &result,
                                   const QString &operationName,
                                   bool refreshEditor);
    void refresh();
    void setErrorMessage(QString errorMessage);

    TextImportModel &m_model;
    PatternEditorViewModel &m_editor;
    TextParseIssueListModel m_issues;
    QString m_name;
    QString m_rawText;
    State m_state = State::Editing;
    QString m_errorMessage;
};

} // namespace gz::presentation
