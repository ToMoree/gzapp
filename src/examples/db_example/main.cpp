#include "demorunner.h"

#include <QGuiApplication>
#include <QDir>
#include <QFileInfo>
#include <QQmlApplicationEngine>
#include <QTextStream>
#include <QTimer>

namespace
{
void configureDatabasePath(const QStringList &arguments)
{
    const qsizetype optionIndex = arguments.indexOf(QStringLiteral("--database-path"));
    if (optionIndex < 0 || optionIndex + 1 >= arguments.size()) {
        return;
    }

    const QString configuredPath = arguments.at(optionIndex + 1);
    const QString absolutePath = QDir::cleanPath(QFileInfo(configuredPath).isAbsolute()
                                                        ? configuredPath
                                                        : QDir::current().absoluteFilePath(configuredPath));
    QCoreApplication::instance()->setProperty("dbExampleDatabasePath", absolutePath);
}

void printResultAndExit(DemoRunner *runner, QCoreApplication *application)
{
    QTextStream output(stdout);
    for (const QString &line : runner->logLines()) {
        output << line << Qt::endl;
    }
    output << runner->status() << Qt::endl;
    application->exit(runner->passed() ? EXIT_SUCCESS : EXIT_FAILURE);
}
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Database Base Example"));

    const QStringList arguments = app.arguments();
    configureDatabasePath(arguments);
    if (arguments.contains(QStringLiteral("--headless"))) {
        DemoRunner runner;
        QObject::connect(&runner, &DemoRunner::runningChanged, &app, [&runner, &app] {
            if (!runner.running()) {
                printResultAndExit(&runner, &app);
            }
        });
        QTimer::singleShot(0, &runner, &DemoRunner::runAllTests);
        return app.exec();
    }

    QQmlApplicationEngine engine;
    QObject::connect(
            &engine,
            &QQmlApplicationEngine::objectCreationFailed,
            &app,
            [] { QCoreApplication::exit(EXIT_FAILURE); },
            Qt::QueuedConnection);
    engine.loadFromModule("GzApp.DbExample", "Main");

    if (arguments.contains(QStringLiteral("--qml-smoke"))) {
        if (engine.rootObjects().isEmpty()) {
            return EXIT_FAILURE;
        }
        DemoRunner *runner = engine.rootObjects().constFirst()->findChild<DemoRunner *>();
        if (runner == nullptr) {
            return EXIT_FAILURE;
        }
        QObject::connect(runner, &DemoRunner::runningChanged, &app, [runner, &app] {
            if (!runner->running()) {
                printResultAndExit(runner, &app);
            }
        });
        if (!runner->running()) {
            QTimer::singleShot(0, runner, &DemoRunner::runAllTests);
        }
    }

    return app.exec();
}
