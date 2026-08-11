#include "appcontroller.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QTextStream>
#include <QTimer>

#include <cstdlib>

namespace
{
void configureDatabasePath(const QStringList &arguments)
{
    const qsizetype optionIndex = arguments.indexOf(QStringLiteral("--database-path"));
    if (optionIndex < 0 || optionIndex + 1 >= arguments.size())
        return;

    const QString configuredPath = arguments.at(optionIndex + 1);
    const QString absolutePath =
            QDir::cleanPath(QFileInfo(configuredPath).isAbsolute()
                                    ? configuredPath
                                    : QDir::current().absoluteFilePath(configuredPath));
    QCoreApplication::instance()->setProperty("gzAppDatabasePath", absolutePath);
}
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material"));
    QCoreApplication::setOrganizationName(QStringLiteral("GzApp"));
    QCoreApplication::setApplicationName(QStringLiteral("gz_app"));

    const QStringList arguments = app.arguments();
    configureDatabasePath(arguments);

    QQmlApplicationEngine engine;
    QObject::connect(
            &engine,
            &QQmlApplicationEngine::objectCreationFailed,
            &app,
            [] { QCoreApplication::exit(EXIT_FAILURE); },
            Qt::QueuedConnection);
    engine.loadFromModule("GzApp", "Main");

    if (arguments.contains(QStringLiteral("--qml-smoke"))) {
        // 使用非零延迟保证退出检查发生在 app.exec() 启动主事件循环之后。
        QTimer::singleShot(1, &app, [&engine] {
            AppController *controller = nullptr;
            if (!engine.rootObjects().isEmpty()) {
                controller = engine.rootObjects().constFirst()->findChild<AppController *>();
            }

            QTextStream output(stdout);
            if (controller != nullptr) {
                output << controller->statusText() << Qt::endl;
                output << controller->databasePath() << Qt::endl;
            }
            const bool dependenciesReady = controller != nullptr
                    && controller->homeViewModel() != nullptr
                    && controller->patternEditorViewModel() != nullptr
                    && controller->textImportViewModel() != nullptr
                    && controller->projectViewModel() != nullptr;
            const int exitCode = controller != nullptr && controller->isReady()
                    && dependenciesReady ? EXIT_SUCCESS : EXIT_FAILURE;
            output.flush();
            std::exit(exitCode);
        });
    }

    return app.exec();
}
