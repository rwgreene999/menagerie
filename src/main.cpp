#include "AppConfig.h"
#include "CommandLine.h"
#include "MenagerieSettings.h"
#include "ui/MenagerieWidget.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QTimer>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("menagerie"));
    QApplication::setApplicationDisplayName(QStringLiteral("Menagerie"));
    QCoreApplication::setOrganizationName(QStringLiteral("Misty Mountain Group"));
    QCoreApplication::setApplicationVersion(QStringLiteral(MENAGERIE_VERSION));
    application.setWindowIcon(QIcon(QStringLiteral(":/icons/menagerie-256.png")));

    menagerie::CommandLine commandLine;
    if (!commandLine.parse(application)) {
        qCritical().noquote() << "menagerie:" << commandLine.errorString();
        return 2;
    }

    const QString configPath = commandLine.configPath.isEmpty()
                                   ? menagerie::AppConfig::defaultPath()
                                   : commandLine.configPath;

    menagerie::MenagerieSettings settings = menagerie::AppConfig::load(configPath);
    if (commandLine.resetConfig) {
        settings = menagerie::MenagerieSettings{};
        if (!commandLine.noSave) {
            menagerie::AppConfig::save(configPath, settings);
        }
    }
    commandLine.applyTo(settings);
    settings.sanitize();

    QString spriteDirectory = commandLine.spriteDirectory;
    if (spriteDirectory.isEmpty()) {
        spriteDirectory = qEnvironmentVariable("MENAGERIE_SPRITE_DIR");
    }

    if (!commandLine.screenshotPath.isEmpty()) {
        menagerie::MainWindow window(settings, configPath, spriteDirectory, !commandLine.noSave);
        window.resize(1280, 800);
        window.show();
        application.processEvents();

        window.menagerieWidget()->applySettings(settings);
        window.menagerieWidget()->advanceForTest(9.0);
        const QImage frame = window.menagerieWidget()->grabFrame();

        const QFileInfo outputInfo(commandLine.screenshotPath);
        QDir().mkpath(outputInfo.absolutePath());
        if (!frame.save(commandLine.screenshotPath)) {
            qCritical().noquote()
                << "menagerie: could not write screenshot" << commandLine.screenshotPath;
            return 1;
        }
        qInfo().noquote() << "wrote" << commandLine.screenshotPath;
        return 0;
    }

    menagerie::MainWindow window(settings, configPath, spriteDirectory, !commandLine.noSave);
    window.show();
    if (settings.fullscreen) {
        window.showFullScreen();
    }

    QObject::connect(&application, &QCoreApplication::aboutToQuit, &window,
                     &menagerie::MainWindow::saveNow);

    if (commandLine.smokeTest) {
        QTimer::singleShot(1500, &application, &QCoreApplication::quit);
    }

    return application.exec();
}
