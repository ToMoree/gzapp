#pragma once

#include "presentation/model/homemodel.h"
#include "presentation/model/patternlibraryfiltermodel.h"
#include "presentation/model/patternsummarylistmodel.h"
#include "presentation/model/projectsummarylistmodel.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <QUrl>

namespace gz::presentation {

class HomeViewModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(Route route READ route NOTIFY routeChanged FINAL)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged FINAL)
    Q_PROPERTY(bool hasActiveProject READ hasActiveProject
                       NOTIFY hasActiveProjectChanged FINAL)
    Q_PROPERTY(int patternCount READ patternCount NOTIFY patternCountChanged FINAL)
    Q_PROPERTY(int projectCount READ projectCount NOTIFY projectsChanged FINAL)
    Q_PROPERTY(QString activeProjectName READ activeProjectName NOTIFY projectsChanged FINAL)
    Q_PROPERTY(QString activeInstruction READ activeInstruction NOTIFY projectsChanged FINAL)
    Q_PROPERTY(int activeProgressPercent READ activeProgressPercent NOTIFY projectsChanged FINAL)
    Q_PROPERTY(QUrl activeCoverUrl READ activeCoverUrl NOTIFY projectsChanged FINAL)
    Q_PROPERTY(QAbstractItemModel *projects READ projects CONSTANT FINAL)
    Q_PROPERTY(QAbstractItemModel *patterns READ patterns CONSTANT FINAL)
    Q_PROPERTY(QAbstractItemModel *libraryPatterns READ libraryPatterns CONSTANT FINAL)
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
    [[nodiscard]] int projectCount() const noexcept;
    [[nodiscard]] QString activeProjectName() const;
    [[nodiscard]] QString activeInstruction() const;
    [[nodiscard]] int activeProgressPercent() const noexcept;
    [[nodiscard]] QUrl activeCoverUrl() const;
    [[nodiscard]] QAbstractItemModel *projects() noexcept;
    [[nodiscard]] QAbstractItemModel *patterns() noexcept;
    [[nodiscard]] QAbstractItemModel *libraryPatterns() noexcept;
    [[nodiscard]] QString errorMessage() const;

    Q_INVOKABLE bool load();
    Q_INVOKABLE bool startProject(const QString &patternId);
    Q_INVOKABLE bool continueProject(const QString &projectId);
    Q_INVOKABLE bool continuePattern(const QString &patternId);
    Q_INVOKABLE bool patternHasProject(const QString &patternId) const;
    Q_INVOKABLE bool removePattern(const QString &patternId);
    Q_INVOKABLE bool showHome();
    Q_INVOKABLE bool showActiveProject();
    Q_INVOKABLE void clearError();

signals:
    void routeChanged();
    void busyChanged();
    void hasActiveProjectChanged();
    void patternCountChanged();
    void projectsChanged();
    void errorMessageChanged();

private:
    [[nodiscard]] bool applyResult(const HomeModelResult &result,
                                   const QString &operationName);
    void synchronize();
    void setBusy(bool busy);
    void setErrorMessage(QString errorMessage);

    HomeModel &m_model;
    PatternSummaryListModel m_patterns;
    PatternLibraryFilterModel m_libraryPatterns;
    ProjectSummaryListModel m_projects;
    Route m_route = Route::Home;
    bool m_busy = false;
    bool m_hasActiveProject = false;
    QString m_activeProjectName;
    QString m_activeInstruction;
    int m_activeProgressPercent = 0;
    QUrl m_activeCoverUrl;
    QString m_errorMessage;
};

} // namespace gz::presentation
