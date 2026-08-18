#pragma once

#include "presentation/model/projectexecutionmodel.h"
#include "presentation/model/projectsteplistmodel.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QTimer>

#include <functional>

namespace gz::presentation {

class ProjectExecutionViewModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool hasProject READ hasProject NOTIFY projectChanged FINAL)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged FINAL)
    Q_PROPERTY(QString projectId READ projectId NOTIFY projectChanged FINAL)
    Q_PROPERTY(QString patternName READ patternName NOTIFY projectChanged FINAL)
    Q_PROPERTY(QString hookSize READ hookSize NOTIFY projectChanged FINAL)
    Q_PROPERTY(QString yarnName READ yarnName NOTIFY projectChanged FINAL)
    Q_PROPERTY(QStringList yarnColors READ yarnColors NOTIFY projectChanged FINAL)
    Q_PROPERTY(QString notes READ notes NOTIFY projectChanged FINAL)
    Q_PROPERTY(bool detailedMode READ detailedMode WRITE setDetailedMode NOTIFY detailedModeChanged FINAL)
    Q_PROPERTY(QString currentRoundLabel READ currentRoundLabel
                       NOTIFY positionChanged FINAL)
    Q_PROPERTY(QString currentInstruction READ currentInstruction
                       NOTIFY positionChanged FINAL)
    Q_PROPERTY(int currentRepeat READ currentRepeat NOTIFY positionChanged FINAL)
    Q_PROPERTY(int repeatTotal READ repeatTotal NOTIFY positionChanged FINAL)
    Q_PROPERTY(bool canMovePrevious READ canMovePrevious NOTIFY positionChanged FINAL)
    Q_PROPERTY(bool atLastPosition READ atLastPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(int currentStepIndex READ currentStepIndex NOTIFY positionChanged FINAL)
    Q_PROPERTY(int stepCount READ stepCount NOTIFY positionChanged FINAL)
    Q_PROPERTY(bool timingRunning READ timingRunning NOTIFY timingRunningChanged FINAL)
    Q_PROPERTY(qint64 currentElapsedMs READ currentElapsedMs
                       NOTIFY currentElapsedMsChanged FINAL)
    Q_PROPERTY(bool completionRequired READ completionRequired
                       NOTIFY completionRequiredChanged FINAL)
    Q_PROPERTY(QAbstractItemModel *steps READ steps CONSTANT FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)

public:
    using Clock = std::function<qint64()>;

    explicit ProjectExecutionViewModel(ProjectExecutionModel &model,
                                       Clock clock = {},
                                       QObject *parent = nullptr);

    [[nodiscard]] bool hasProject() const noexcept;
    [[nodiscard]] bool isBusy() const noexcept;
    [[nodiscard]] QString projectId() const;
    [[nodiscard]] QString patternName() const;
    [[nodiscard]] QString hookSize() const;
    [[nodiscard]] QString yarnName() const;
    [[nodiscard]] QStringList yarnColors() const;
    [[nodiscard]] QString notes() const;
    [[nodiscard]] bool detailedMode() const noexcept;
    [[nodiscard]] QString currentRoundLabel() const;
    [[nodiscard]] QString currentInstruction() const;
    [[nodiscard]] int currentRepeat() const noexcept;
    [[nodiscard]] int repeatTotal() const noexcept;
    [[nodiscard]] bool canMovePrevious() const noexcept;
    [[nodiscard]] bool atLastPosition() const noexcept;
    [[nodiscard]] int currentStepIndex() const noexcept;
    [[nodiscard]] int stepCount() const noexcept;
    [[nodiscard]] bool timingRunning() const noexcept;
    [[nodiscard]] qint64 currentElapsedMs() const noexcept;
    [[nodiscard]] bool completionRequired() const noexcept;
    [[nodiscard]] QAbstractItemModel *steps() noexcept;
    [[nodiscard]] QString errorMessage() const;

    Q_INVOKABLE bool load();
    Q_INVOKABLE bool moveNext();
    Q_INVOKABLE bool movePrevious();
    Q_INVOKABLE bool jumpTo(int roundIndex, int stepIndex);
    Q_INVOKABLE bool restartFrom(int roundIndex, int stepIndex);
    Q_INVOKABLE bool pauseTiming();
    Q_INVOKABLE bool resumeTiming();
    Q_INVOKABLE bool finish();
    Q_INVOKABLE bool finishAndRestart();
    Q_INVOKABLE bool abandon();
    Q_INVOKABLE void setDetailedMode(bool detailed);
    Q_INVOKABLE void cancelCompletion();
    Q_INVOKABLE void clearError();

signals:
    void projectChanged();
    void detailedModeChanged();
    void busyChanged();
    void positionChanged();
    void timingRunningChanged();
    void currentElapsedMsChanged();
    void completionRequiredChanged();
    void errorMessageChanged();

private:
    [[nodiscard]] bool applyResult(const ProjectModelResult &result,
                                   const QString &operationName);
    void refresh();
    void setBusy(bool busy);
    void setCompletionRequired(bool required);
    void setErrorMessage(QString errorMessage);

    ProjectExecutionModel &m_model;
    Clock m_clock;
    ProjectStepListModel m_steps;
    QTimer m_timer;
    bool m_hasProject = false;
    bool m_busy = false;
    QString m_projectId;
    QString m_patternName;
    QString m_hookSize;
    QString m_yarnName;
    QStringList m_yarnColors;
    QString m_notes;
    bool m_detailedMode = false;
    QString m_currentRoundLabel;
    QString m_currentInstruction;
    int m_currentRepeat = 0;
    int m_repeatTotal = 0;
    bool m_canMovePrevious = false;
    bool m_atLastPosition = false;
    int m_currentStepIndex = 0;
    int m_stepCount = 0;
    bool m_timingRunning = false;
    qint64 m_currentElapsedMs = 0;
    bool m_completionRequired = false;
    QString m_errorMessage;

private slots:
    void refreshElapsedTime();
};

} // namespace gz::presentation
