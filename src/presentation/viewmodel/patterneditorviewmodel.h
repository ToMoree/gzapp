#pragma once

#include "application/textpatternparser.h"
#include "presentation/model/patterneditormodel.h"
#include "presentation/model/patternstructurelistmodel.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QSet>
#include <QStringList>

namespace gz::presentation {

class PatternEditorViewModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool hasPattern READ hasPattern NOTIFY hasPatternChanged FINAL)
    Q_PROPERTY(bool dirty READ isDirty NOTIFY dirtyChanged FINAL)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged FINAL)
    Q_PROPERTY(QString patternId READ patternId NOTIFY patternIdChanged FINAL)
    Q_PROPERTY(QString name READ name NOTIFY nameChanged FINAL)
    Q_PROPERTY(QString rawText READ rawText NOTIFY rawTextChanged FINAL)
    Q_PROPERTY(int status READ status NOTIFY statusChanged FINAL)
    Q_PROPERTY(int roundCount READ roundCount NOTIFY roundCountChanged FINAL)
    Q_PROPERTY(bool canSaveDraft READ canSaveDraft NOTIFY validationChanged FINAL)
    Q_PROPERTY(bool canSaveReady READ canSaveReady NOTIFY validationChanged FINAL)
    Q_PROPERTY(QStringList validationPaths READ validationPaths
                       NOTIFY validationChanged FINAL)
    Q_PROPERTY(QAbstractItemModel *rounds READ rounds CONSTANT FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)

public:
    explicit PatternEditorViewModel(PatternEditorModel &model,
                                    QObject *parent = nullptr);

    [[nodiscard]] bool hasPattern() const noexcept;
    [[nodiscard]] bool isDirty() const noexcept;
    [[nodiscard]] bool isBusy() const noexcept;
    [[nodiscard]] QString patternId() const;
    [[nodiscard]] QString name() const;
    [[nodiscard]] QString rawText() const;
    [[nodiscard]] int status() const noexcept;
    [[nodiscard]] int roundCount() const noexcept;
    [[nodiscard]] bool canSaveDraft() const noexcept;
    [[nodiscard]] bool canSaveReady() const noexcept;
    [[nodiscard]] QStringList validationPaths() const;
    [[nodiscard]] QAbstractItemModel *rounds() noexcept;
    [[nodiscard]] QString errorMessage() const;

    Q_INVOKABLE bool createNew();
    Q_INVOKABLE bool load(const QString &patternId);
    Q_INVOKABLE bool changeName(const QString &name);
    Q_INVOKABLE bool changeRawText(const QString &rawText);
    Q_INVOKABLE bool addRound(const QString &label, const QString &sourceText);
    Q_INVOKABLE bool updateRound(int roundIndex,
                                 const QString &label,
                                 const QString &sourceText);
    Q_INVOKABLE bool moveRound(int fromIndex, int toIndex);
    Q_INVOKABLE bool removeRound(int roundIndex);
    Q_INVOKABLE bool addStep(int roundIndex,
                             const QString &instruction,
                             int repeatTotal = 1);
    Q_INVOKABLE bool updateStep(int roundIndex,
                                int stepIndex,
                                const QString &instruction,
                                int repeatTotal);
    Q_INVOKABLE bool moveStep(int roundIndex, int fromIndex, int toIndex);
    Q_INVOKABLE bool removeStep(int roundIndex, int stepIndex);
    Q_INVOKABLE bool saveDraft();
    Q_INVOKABLE bool saveReady();
    Q_INVOKABLE void clearError();

    void refresh();
    void setFormatIssues(const QList<application::TextParseIssue> &issues);

signals:
    void hasPatternChanged();
    void dirtyChanged();
    void busyChanged();
    void patternIdChanged();
    void nameChanged();
    void rawTextChanged();
    void statusChanged();
    void roundCountChanged();
    void validationChanged();
    void errorMessageChanged();

private:
    [[nodiscard]] bool applyResult(const PatternEditorResult &result,
                                   const QString &operationName);
    void setBusy(bool busy);
    void setErrorMessage(QString errorMessage);
    void setValidationPaths(QStringList paths);
    void clearFormatIssue(int roundIndex);
    void clearFormatIssues();

    PatternEditorModel &m_model;
    PatternStructureListModel m_rounds;
    bool m_hasPattern = false;
    bool m_dirty = false;
    bool m_busy = false;
    QString m_patternId;
    QString m_name;
    QString m_rawText;
    int m_status = static_cast<int>(domain::PatternStatus::Draft);
    bool m_canSaveDraft = false;
    bool m_canSaveReady = false;
    QStringList m_validationPaths;
    QSet<QString> m_invalidRoundIds;
    QString m_errorMessage;
};

} // namespace gz::presentation
