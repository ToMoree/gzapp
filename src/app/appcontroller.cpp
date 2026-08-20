#include "appcontroller.h"

#include "application/completionhistoryservice.h"
#include "application/patternimageservice.h"
#include "application/patternservice.h"
#include "application/imagerecognitionservice.h"
#include "application/projectservice.h"
#include "application/textpatternparser.h"
#include "database/base/dbconnectionpool.h"
#include "database/migration/migrationmanager.h"
#include "database/sp_call/activeprojectrepository.h"
#include "database/sp_call/completionsummaryrepository.h"
#include "database/sp_call/imageassetrepository.h"
#include "database/sp_call/patternrepository.h"
#include "presentation/model/homemodel.h"
#include "presentation/model/patterneditormodel.h"
#include "presentation/model/projectexecutionmodel.h"
#include "presentation/model/textimportmodel.h"
#ifdef Q_OS_ANDROID
#include "recognition/androidmlkitocrengine.h"
#else
#include "recognition/tesseractocrengine.h"
#endif

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QUrl>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace
{
QString configuredDatabasePath()
{
    const QString overridePath = QCoreApplication::instance()
                                         ->property("gzAppDatabasePath")
                                         .toString();
    if (!overridePath.isEmpty()) {
        return QDir::cleanPath(QFileInfo(overridePath).absoluteFilePath());
    }

    const QString dataDirectory =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory.isEmpty()) {
        return {};
    }
    return QDir(dataDirectory).filePath(QStringLiteral("gz_app.sqlite"));
}
}

AppController::AppController(QObject *parent)
    : QObject(parent)
{
    connect(qGuiApp, &QGuiApplication::applicationStateChanged,
            this, &AppController::handleApplicationState);
    initialize();
}

AppController::~AppController()
{
    if (m_projectViewModel && m_projectViewModel->hasProject()) {
        (void)m_projectViewModel->pauseTiming();
    }
    resetDependencies();
    DB_CNT_POOL->closeCurrentThreadConnections();
}

bool AppController::initializationComplete() const noexcept
{
    return m_initializationComplete;
}

bool AppController::isReady() const noexcept
{
    return m_ready;
}

QString AppController::statusText() const
{
    return m_statusText;
}

QString AppController::databasePath() const
{
    return m_databasePath;
}

int AppController::schemaVersion() const noexcept
{
    return m_schemaVersion;
}

QString AppController::qaPage() const
{
    return QCoreApplication::instance()->property("gzAppQaPage").toString();
}

QString AppController::qaPatternId() const
{
    return QCoreApplication::instance()->property("gzAppQaPatternId").toString();
}

gz::presentation::HomeViewModel *AppController::homeViewModel() const noexcept
{
    return m_homeViewModel.get();
}

gz::presentation::PatternEditorViewModel *
AppController::patternEditorViewModel() const noexcept
{
    return m_patternEditorViewModel.get();
}

gz::presentation::TextImportViewModel *
AppController::textImportViewModel() const noexcept
{
    return m_textImportViewModel.get();
}

gz::presentation::ProjectExecutionViewModel *
AppController::projectViewModel() const noexcept
{
    return m_projectViewModel.get();
}

gz::presentation::ImageRecognitionViewModel *
AppController::imageRecognitionViewModel() const noexcept
{
    return m_imageRecognitionViewModel.get();
}

gz::presentation::CompletionHistoryViewModel *
AppController::completionHistoryViewModel() const noexcept
{
    return m_completionHistoryViewModel.get();
}

QString AppController::createShareImagePath() const
{
    const QString cacheRoot = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    const QString shareDirectory = QDir(cacheRoot).filePath(QStringLiteral("share"));
    if (cacheRoot.isEmpty() || !QDir().mkpath(shareDirectory)) return {};
    return QDir(shareDirectory).filePath(QStringLiteral("gzapp-pattern.png"));
}

bool AppController::shareImage(const QString &path) const
{
    const QString absolutePath = QFileInfo(path).absoluteFilePath();
    if (!QFileInfo::exists(absolutePath)) return false;
#ifdef Q_OS_ANDROID
    const QJniObject javaPath = QJniObject::fromString(absolutePath);
    const QJniObject javaTitle = QJniObject::fromString(tr("分享图解"));
    return QJniObject::callStaticMethod<jboolean>(
            "com/tomoree/gzapp/AndroidShareBridge", "shareImage",
            "(Ljava/lang/String;Ljava/lang/String;)Z",
            javaPath.object<jstring>(), javaTitle.object<jstring>());
#else
    return QDesktopServices::openUrl(QUrl::fromLocalFile(absolutePath));
#endif
}

bool AppController::backgroundApplication() const
{
#ifdef Q_OS_ANDROID
    return QJniObject::callStaticMethod<jboolean>(
            "com/tomoree/gzapp/GzActivity", "backgroundApplication", "()Z");
#else
    return false;
#endif
}

void AppController::initialize()
{
    resetDependencies();
    setInitializationComplete(false);
    setReady(false);
    setSchemaVersion(0);

    const QString path = configuredDatabasePath();
    setDatabasePath(path);
    if (path.isEmpty()) {
        setStatusText(tr("无法确定应用数据目录。"));
        setInitializationComplete(true);
        return;
    }

    const QString parentDirectory = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(parentDirectory)) {
        setStatusText(tr("无法创建数据库目录：%1").arg(parentDirectory));
        setInitializationComplete(true);
        return;
    }

    DB_CNT_POOL->closeCurrentThreadConnections();
    DB_CNT_POOL->setConnectParameter({
            {QStringLiteral("db_type"), QStringLiteral("QSQLITE")},
            {QStringLiteral("db_name"), path},
    });

    const gz::database::MigrationManager migrationManager;
    const gz::database::DatabaseWriteResult migration = migrationManager.migrate();
    if (!migration.success) {
        setStatusText(tr("数据库初始化失败：%1").arg(migration.error.message));
        setInitializationComplete(true);
        return;
    }

    const gz::database::DatabaseValueResult<int> version = migrationManager.currentVersion();
    if (!version.isSuccess()) {
        setStatusText(tr("无法读取数据库版本：%1").arg(version.error.message));
        setInitializationComplete(true);
        return;
    }

    setSchemaVersion(*version.value);
    if (!initializeDependencies()) {
        setInitializationComplete(true);
        return;
    }
    setStatusText(tr("应用基础环境已就绪"));
    setReady(true);
    setInitializationComplete(true);
}

bool AppController::initializeDependencies()
{
    m_patternRepository = std::make_unique<gz::database::PatternRepository>();
    m_imageAssetRepository = std::make_unique<gz::database::ImageAssetRepository>();
    m_projectRepository = std::make_unique<gz::database::ActiveProjectRepository>();
    m_completionRepository =
            std::make_unique<gz::database::CompletionSummaryRepository>();
    m_patternService = std::make_unique<gz::application::PatternService>(
            *m_patternRepository);
    m_patternImageService = std::make_unique<gz::application::PatternImageService>(
            *m_imageAssetRepository, QFileInfo(m_databasePath).absolutePath());
    m_projectService = std::make_unique<gz::application::ProjectService>(
            *m_patternRepository, *m_projectRepository, *m_completionRepository);
    m_completionHistoryService =
            std::make_unique<gz::application::CompletionHistoryService>(
                    *m_completionRepository);
    m_textParser = std::make_unique<gz::application::TextPatternParser>();
#ifdef Q_OS_ANDROID
    m_ocrEngine = std::make_unique<gz::recognition::AndroidMlKitOcrEngine>();
#else
    m_ocrEngine = std::make_unique<gz::recognition::TesseractOcrEngine>();
#endif
    m_imageRecognitionService =
            std::make_unique<gz::application::ImageRecognitionService>(*m_ocrEngine);
    m_projectModel = std::make_unique<gz::presentation::ProjectExecutionModel>(
            *m_projectService);
    m_patternEditorModel = std::make_unique<gz::presentation::PatternEditorModel>(
            *m_patternService, gz::presentation::PatternEditorModel::IdGenerator{},
            m_patternImageService.get());
    m_textImportModel = std::make_unique<gz::presentation::TextImportModel>(
            *m_textParser, *m_patternEditorModel);
    m_homeModel = std::make_unique<gz::presentation::HomeModel>(
            *m_patternService, *m_projectModel, m_patternImageService.get(),
            m_completionHistoryService.get());
    m_projectViewModel =
            std::make_unique<gz::presentation::ProjectExecutionViewModel>(*m_projectModel);
    m_patternEditorViewModel =
            std::make_unique<gz::presentation::PatternEditorViewModel>(
                    *m_patternEditorModel);
    m_textImportViewModel = std::make_unique<gz::presentation::TextImportViewModel>(
            *m_textImportModel, *m_patternEditorViewModel);
    m_homeViewModel =
            std::make_unique<gz::presentation::HomeViewModel>(*m_homeModel);
    m_imageRecognitionViewModel =
            std::make_unique<gz::presentation::ImageRecognitionViewModel>(
                    *m_imageRecognitionService);
    m_completionHistoryViewModel =
            std::make_unique<gz::presentation::CompletionHistoryViewModel>(
                    *m_completionHistoryService);

    if (!m_homeViewModel->load()) {
        setStatusText(m_homeViewModel->errorMessage());
        resetDependencies();
        return false;
    }
    if (!m_projectViewModel->load()) {
        setStatusText(m_projectViewModel->errorMessage());
        resetDependencies();
        return false;
    }
    emit dependenciesChanged();
    return true;
}

void AppController::resetDependencies()
{
    const bool hadDependencies = m_homeViewModel != nullptr;
    m_completionHistoryViewModel.reset();
    m_imageRecognitionViewModel.reset();
    m_homeViewModel.reset();
    m_textImportViewModel.reset();
    m_patternEditorViewModel.reset();
    m_projectViewModel.reset();
    m_homeModel.reset();
    m_textImportModel.reset();
    m_patternEditorModel.reset();
    m_projectModel.reset();
    m_textParser.reset();
    m_imageRecognitionService.reset();
    m_ocrEngine.reset();
    m_projectService.reset();
    m_completionHistoryService.reset();
    m_patternImageService.reset();
    m_patternService.reset();
    m_completionRepository.reset();
    m_projectRepository.reset();
    m_imageAssetRepository.reset();
    m_patternRepository.reset();
    if (hadDependencies) {
        emit dependenciesChanged();
    }
}

void AppController::handleApplicationState(Qt::ApplicationState state)
{
    if (!m_projectViewModel || !m_projectViewModel->hasProject()) {
        return;
    }
    if (state == Qt::ApplicationActive) {
        if (m_resumeTimingOnActive) {
            (void)m_projectViewModel->resumeTiming();
            m_resumeTimingOnActive = false;
        }
    } else if (state == Qt::ApplicationInactive
               || state == Qt::ApplicationSuspended
               || state == Qt::ApplicationHidden) {
        m_resumeTimingOnActive = m_projectViewModel->timingRunning();
        if (m_resumeTimingOnActive)
            (void)m_projectViewModel->pauseTiming();
    }
}

void AppController::setInitializationComplete(bool complete)
{
    if (m_initializationComplete == complete)
        return;

    m_initializationComplete = complete;
    emit initializationCompleteChanged();
}

void AppController::setReady(bool ready)
{
    if (m_ready == ready)
        return;

    m_ready = ready;
    emit readyChanged();
}

void AppController::setStatusText(const QString &statusText)
{
    if (m_statusText == statusText)
        return;

    m_statusText = statusText;
    emit statusTextChanged();
}

void AppController::setDatabasePath(const QString &databasePath)
{
    if (m_databasePath == databasePath)
        return;

    m_databasePath = databasePath;
    emit databasePathChanged();
}

void AppController::setSchemaVersion(int schemaVersion)
{
    if (m_schemaVersion == schemaVersion)
        return;

    m_schemaVersion = schemaVersion;
    emit schemaVersionChanged();
}
