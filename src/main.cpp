#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSettings>
#include <QUrl>
#include <QtGlobal>

#include "MusicDeck.h"
#include "PomodoroController.h"

int main(int argc, char *argv[])
{
#ifdef Q_OS_LINUX
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORMTHEME")) {
        qputenv("QT_QPA_PLATFORMTHEME", QByteArrayLiteral("xdgdesktopportal"));
    }
#endif

    QQuickStyle::setStyle(QStringLiteral("Material"));
    QQuickStyle::setFallbackStyle(QStringLiteral("Fusion"));

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("pomomusic"));
    QGuiApplication::setOrganizationName(QStringLiteral("pomomusic"));
    QGuiApplication::setDesktopFileName(QStringLiteral("pomomusic"));

    MusicDeck musicDeck;
    PomodoroController pomodoro;
    QSettings settings;

    pomodoro.setWorkMinutes(settings.value(QStringLiteral("timer/workMinutes"), pomodoro.workMinutes()).toInt());
    pomodoro.setRestMinutes(settings.value(QStringLiteral("timer/restMinutes"), pomodoro.restMinutes()).toInt());

    const QString workFolder = settings.value(QStringLiteral("music/workFolder")).toString();
    if (!workFolder.isEmpty()) {
        musicDeck.setWorkFolder(QUrl::fromLocalFile(workFolder));
    }

    const QString restFolder = settings.value(QStringLiteral("music/restFolder")).toString();
    if (!restFolder.isEmpty()) {
        musicDeck.setRestFolder(QUrl::fromLocalFile(restFolder));
    }

    QObject::connect(&pomodoro, &PomodoroController::switchedToWork,
                     &musicDeck, &MusicDeck::startWorkMusic);
    QObject::connect(&pomodoro, &PomodoroController::switchedToRest,
                     &musicDeck, &MusicDeck::startRestMusic);
    QObject::connect(&pomodoro, &PomodoroController::durationsChanged, &settings, [&settings, &pomodoro] {
        settings.setValue(QStringLiteral("timer/workMinutes"), pomodoro.workMinutes());
        settings.setValue(QStringLiteral("timer/restMinutes"), pomodoro.restMinutes());
    });
    QObject::connect(&musicDeck, &MusicDeck::foldersChanged, &settings, [&settings, &musicDeck] {
        settings.setValue(QStringLiteral("music/workFolder"), musicDeck.workFolder());
        settings.setValue(QStringLiteral("music/restFolder"), musicDeck.restFolder());
    });

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("musicDeck"), &musicDeck);
    engine.rootContext()->setContextProperty(QStringLiteral("pomodoro"), &pomodoro);
    engine.loadFromModule("Pomomusic", "Main");

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
