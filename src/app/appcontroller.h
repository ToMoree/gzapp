#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>

class AppController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool initializationComplete READ initializationComplete
                       NOTIFY initializationCompleteChanged FINAL)
    Q_PROPERTY(bool ready READ isReady NOTIFY readyChanged FINAL)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged FINAL)
    Q_PROPERTY(QString databasePath READ databasePath NOTIFY databasePathChanged FINAL)
    Q_PROPERTY(int schemaVersion READ schemaVersion NOTIFY schemaVersionChanged FINAL)

public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController() override;

    [[nodiscard]] bool initializationComplete() const noexcept;
    [[nodiscard]] bool isReady() const noexcept;
    [[nodiscard]] QString statusText() const;
    [[nodiscard]] QString databasePath() const;
    [[nodiscard]] int schemaVersion() const noexcept;

    Q_INVOKABLE void initialize();

signals:
    void initializationCompleteChanged();
    void readyChanged();
    void statusTextChanged();
    void databasePathChanged();
    void schemaVersionChanged();

private:
    void setInitializationComplete(bool complete);
    void setReady(bool ready);
    void setStatusText(const QString &statusText);
    void setDatabasePath(const QString &databasePath);
    void setSchemaVersion(int schemaVersion);

    bool m_initializationComplete = false;
    bool m_ready = false;
    QString m_statusText;
    QString m_databasePath;
    int m_schemaVersion = 0;
};
