#include "editor/DocumentController.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSaveFile>
#include <QTimer>

#include <memory>

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);

    QCoreApplication::setApplicationName(QStringLiteral("Inkstill"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QCoreApplication::setOrganizationName(QStringLiteral("Scotte Liu"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("scotteliu.github.io"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Inkstill native Markdown workspace"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(
        QStringLiteral("file"),
        QStringLiteral("Markdown file to open."),
        QStringLiteral("[file]"));
    const QCommandLineOption benchmarkReadyFile(
        QStringLiteral("benchmark-ready-file"),
        QStringLiteral("Internal: write first-frame milliseconds to a file."),
        QStringLiteral("path"));
    parser.addOption(benchmarkReadyFile);
    parser.process(application);

    const QStringList positionalArguments = parser.positionalArguments();
    const QString startupPath = positionalArguments.isEmpty()
        ? QString()
        : QFileInfo(positionalArguments.first()).absoluteFilePath();
    const QString benchmarkPath = parser.value(benchmarkReadyFile);
    QElapsedTimer startupTimer;
    startupTimer.start();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &application,
        [] { QCoreApplication::exit(EXIT_FAILURE); },
        Qt::QueuedConnection);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &application,
        [&startupPath, &benchmarkPath, &startupTimer](QObject *object, const QUrl &) {
            if (object == nullptr) {
                return;
            }

            if (!startupPath.isEmpty()) {
                if (auto *controller =
                        object->findChild<inkstill::DocumentController *>(
                            QStringLiteral("documentController"))) {
                    QTimer::singleShot(0, controller, [controller, startupPath] {
                        controller->openUrl(QUrl::fromLocalFile(startupPath));
                    });
                }
            }

            auto *window = qobject_cast<QQuickWindow *>(object);
            if (window == nullptr || benchmarkPath.isEmpty()) {
                return;
            }
            const auto recorded = std::make_shared<bool>(false);
            QObject::connect(
                window,
                &QQuickWindow::frameSwapped,
                window,
                [recorded, benchmarkPath, &startupTimer] {
                    if (*recorded) {
                        return;
                    }
                    *recorded = true;
                    QSaveFile output(benchmarkPath);
                    if (output.open(QIODevice::WriteOnly | QIODevice::Text)) {
                        output.write(QByteArray::number(startupTimer.elapsed()));
                        output.write("\n");
                        output.commit();
                    }
                });
        });

    engine.loadFromModule(QStringLiteral("Inkstill"), QStringLiteral("Main"));
    return application.exec();
}
