// gshift — change what a Logitech G402's buttons do, in the mouse itself.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

#include "backend.h"
#include "cli.h"
#include "inhibitor.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    if (argc > 1 && isCliCommand(argv[1])) {
        QCoreApplication app(argc, argv);
        return runCli(app.arguments().mid(1));
    }

    QGuiApplication app(argc, argv);
    app.setApplicationName("gshift");
    app.setApplicationVersion("0.1.0");

    // Matches the window to gshift.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("gshift");
    app.setWindowIcon(QIcon::fromTheme("gshift"));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;
    Inhibitor inhibitor;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("inhibitor", &inhibitor);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
