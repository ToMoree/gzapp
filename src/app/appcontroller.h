#pragma once

#include "presentation/viewmodel/completionhistoryviewmodel.h"
#include "presentation/viewmodel/homeviewmodel.h"
#include "presentation/viewmodel/imagerecognitionviewmodel.h"
#include "presentation/viewmodel/patterneditorviewmodel.h"
#include "presentation/viewmodel/projectexecutionviewmodel.h"
#include "presentation/viewmodel/textimportviewmodel.h"

#include <QObject>
#include <QQmlEngine>
#include <QString>

#include <memory>

namespace gz::application {
class PatternService;
class PatternImageService;
class CompletionHistoryService;
class ImageRecognitionService;
class ProjectService;
class TextPatternParser;
}

namespace gz::database {
class ActiveProjectRepository;
class CompletionSummaryRepository;
class PatternRepository;
class ImageAssetRepository;
}

namespace gz::presentation {
class HomeModel;
class PatternEditorModel;
class ProjectExecutionModel;
class TextImportModel;
}

namespace gz::recognition {
class OcrEngine;
}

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
    Q_PROPERTY(QString qaPage READ qaPage CONSTANT FINAL)
    Q_PROPERTY(QString qaPatternId READ qaPatternId CONSTANT FINAL)
    Q_PROPERTY(gz::presentation::HomeViewModel *homeViewModel READ homeViewModel
                       NOTIFY dependenciesChanged FINAL)
    Q_PROPERTY(gz::presentation::PatternEditorViewModel *patternEditorViewModel
                       READ patternEditorViewModel NOTIFY dependenciesChanged FINAL)
    Q_PROPERTY(gz::presentation::TextImportViewModel *textImportViewModel
                       READ textImportViewModel NOTIFY dependenciesChanged FINAL)
    Q_PROPERTY(gz::presentation::ProjectExecutionViewModel *projectViewModel
                       READ projectViewModel NOTIFY dependenciesChanged FINAL)
    Q_PROPERTY(gz::presentation::ImageRecognitionViewModel *imageRecognitionViewModel
                       READ imageRecognitionViewModel NOTIFY dependenciesChanged FINAL)
    Q_PROPERTY(gz::presentation::CompletionHistoryViewModel *completionHistoryViewModel
                       READ completionHistoryViewModel NOTIFY dependenciesChanged FINAL)

public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController() override;

    [[nodiscard]] bool initializationComplete() const noexcept;
    [[nodiscard]] bool isReady() const noexcept;
    [[nodiscard]] QString statusText() const;
    [[nodiscard]] QString databasePath() const;
    [[nodiscard]] int schemaVersion() const noexcept;
    [[nodiscard]] QString qaPage() const;
    [[nodiscard]] QString qaPatternId() const;
    [[nodiscard]] gz::presentation::HomeViewModel *homeViewModel() const noexcept;
    [[nodiscard]] gz::presentation::PatternEditorViewModel *patternEditorViewModel()
            const noexcept;
    [[nodiscard]] gz::presentation::TextImportViewModel *textImportViewModel()
            const noexcept;
    [[nodiscard]] gz::presentation::ProjectExecutionViewModel *projectViewModel()
            const noexcept;
    [[nodiscard]] gz::presentation::ImageRecognitionViewModel *imageRecognitionViewModel()
            const noexcept;
    [[nodiscard]] gz::presentation::CompletionHistoryViewModel *completionHistoryViewModel()
            const noexcept;

    Q_INVOKABLE void initialize();
    Q_INVOKABLE QString createShareImagePath() const;
    Q_INVOKABLE bool shareImage(const QString &path) const;
    Q_INVOKABLE bool backgroundApplication() const;

signals:
    void initializationCompleteChanged();
    void readyChanged();
    void statusTextChanged();
    void databasePathChanged();
    void schemaVersionChanged();
    void dependenciesChanged();

private:
    void setInitializationComplete(bool complete);
    void setReady(bool ready);
    void setStatusText(const QString &statusText);
    void setDatabasePath(const QString &databasePath);
    void setSchemaVersion(int schemaVersion);
    [[nodiscard]] bool initializeDependencies();
    void resetDependencies();
    void handleApplicationState(Qt::ApplicationState state);

    std::unique_ptr<gz::database::PatternRepository> m_patternRepository;
    std::unique_ptr<gz::database::ImageAssetRepository> m_imageAssetRepository;
    std::unique_ptr<gz::database::ActiveProjectRepository> m_projectRepository;
    std::unique_ptr<gz::database::CompletionSummaryRepository> m_completionRepository;
    std::unique_ptr<gz::application::PatternService> m_patternService;
    std::unique_ptr<gz::application::PatternImageService> m_patternImageService;
    std::unique_ptr<gz::recognition::OcrEngine> m_ocrEngine;
    std::unique_ptr<gz::application::ImageRecognitionService> m_imageRecognitionService;
    std::unique_ptr<gz::application::ProjectService> m_projectService;
    std::unique_ptr<gz::application::CompletionHistoryService> m_completionHistoryService;
    std::unique_ptr<gz::application::TextPatternParser> m_textParser;
    std::unique_ptr<gz::presentation::ProjectExecutionModel> m_projectModel;
    std::unique_ptr<gz::presentation::PatternEditorModel> m_patternEditorModel;
    std::unique_ptr<gz::presentation::TextImportModel> m_textImportModel;
    std::unique_ptr<gz::presentation::HomeModel> m_homeModel;
    std::unique_ptr<gz::presentation::ProjectExecutionViewModel> m_projectViewModel;
    std::unique_ptr<gz::presentation::PatternEditorViewModel> m_patternEditorViewModel;
    std::unique_ptr<gz::presentation::TextImportViewModel> m_textImportViewModel;
    std::unique_ptr<gz::presentation::HomeViewModel> m_homeViewModel;
    std::unique_ptr<gz::presentation::ImageRecognitionViewModel> m_imageRecognitionViewModel;
    std::unique_ptr<gz::presentation::CompletionHistoryViewModel> m_completionHistoryViewModel;

    bool m_initializationComplete = false;
    bool m_ready = false;
    QString m_statusText;
    QString m_databasePath;
    int m_schemaVersion = 0;
    bool m_resumeTimingOnActive = false;
};
