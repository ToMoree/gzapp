#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QStringList>

class DemoRunner : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString status READ status NOTIFY statusChanged FINAL)
    Q_PROPERTY(QStringList logLines READ logLines NOTIFY logLinesChanged FINAL)
    Q_PROPERTY(QString databasePath READ databasePath CONSTANT FINAL)
    Q_PROPERTY(QStringList stepNames READ stepNames CONSTANT FINAL)
    Q_PROPERTY(QStringList stepDescriptions READ stepDescriptions CONSTANT FINAL)
    Q_PROPERTY(QStringList stepStatuses READ stepStatuses NOTIFY stepsChanged FINAL)
    Q_PROPERTY(int nextStepIndex READ nextStepIndex NOTIFY stepsChanged FINAL)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged FINAL)
    Q_PROPERTY(bool passed READ passed NOTIFY passedChanged FINAL)
    Q_PROPERTY(bool lastStepPassed READ lastStepPassed NOTIFY lastStepPassedChanged FINAL)

public:
    explicit DemoRunner(QObject *parent = nullptr);
    ~DemoRunner() override;

    [[nodiscard]] QString status() const;
    [[nodiscard]] QStringList logLines() const;
    [[nodiscard]] QString databasePath() const;
    [[nodiscard]] QStringList stepNames() const;
    [[nodiscard]] QStringList stepDescriptions() const;
    [[nodiscard]] QStringList stepStatuses() const;
    [[nodiscard]] int nextStepIndex() const;
    [[nodiscard]] bool running() const;
    [[nodiscard]] bool passed() const;
    [[nodiscard]] bool lastStepPassed() const;

    Q_INVOKABLE void runStep(int stepIndex);
    Q_INVOKABLE void runAllTests();
    Q_INVOKABLE void resetDemo();

signals:
    void statusChanged();
    void logLinesChanged();
    void stepsChanged();
    void runningChanged();
    void passedChanged();
    void lastStepPassedChanged();

private:
    struct TestResult
    {
        bool passed = false;
        QStringList logLines;
    };

    void startStep(int stepIndex);
    void handleStepResult(const TestResult &result);
    void resetState();
    [[nodiscard]] TestResult executeStep(int stepIndex, const QString &databasePath) const;

    QFutureWatcher<TestResult> m_watcher;
    QString m_status = QStringLiteral("尚未运行");
    QStringList m_logLines;
    QStringList m_stepStatuses;
    int m_nextStepIndex = 0;
    int m_activeStepIndex = -1;
    bool m_running = false;
    bool m_passed = false;
    bool m_lastStepPassed = false;
    bool m_runAll = false;
};
