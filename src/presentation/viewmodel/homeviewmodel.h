#pragma once

#include "presentation/model/homemodel.h"
#include "presentation/model/patternsummarylistmodel.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QString>

namespace gz::presentation {

class HomeViewModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(Route route READ route NOTIFY routeChanged FINAL)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged FINAL)
    Q_PROPERTY(bool hasActiveProject READ hasActiveProject
                       NOTIFY hasActiveProjectChanged FINAL)
    Q_PROPERTY(int patternCount READ patternCount NOTIFY patternCountChanged FINAL)
    Q_PROPERTY(QAbstractItemModel *patterns READ patterns CONSTANT FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)

public:
    enum class Route
    {
        Home,
        Project,
    };
    Q_ENUM(Route)

    explicit HomeViewModel(HomeModel &model, QObject *parent = nullptr);

    [[nodiscard]] Route route() const noexcept;
    [[nodiscard]] bool isBusy() const noexcept;
    [[nodiscard]] bool hasActiveProject() const noexcept;
    [[nodiscard]] int patternCount() const noexcept;
    [[nodiscard]] QAbstractItemModel *patterns() noexcept;
    [[nodiscard]] QString errorMessage() const;

    Q_INVOKABLE bool load();
    Q_INVOKABLE bool startProject(const QString &patternId);
    Q_INVOKABLE bool removePattern(const QString &patternId);
    Q_INVOKABLE bool showHome();
    Q_INVOKABLE bool showActiveProject();
    Q_INVOKABLE void clearError();

signals:
    void routeChanged();
    void busyChanged();
    void hasActiveProjectChanged();
    void patternCountChanged();
    void errorMessageChanged();

private:
    [[nodiscard]] bool applyResult(const HomeModelResult &result,
                                   const QString &operationName);
    void synchronize();
    void setBusy(bool busy);
    void setErrorMessage(QString errorMessage);

    HomeModel &m_model;
    PatternSummaryListModel m_patterns;
    Route m_route = Route::Home;
    bool m_busy = false;
    bool m_hasActiveProject = false;
    QString m_errorMessage;
};

} // namespace gz::presentation
