#include "app/app.hpp"
#include "app/config_file.hpp"
#include "monitors/monitor_service.hpp"
#include "widgets/widget_manager.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QStandardPaths>

namespace {

/// Asks a copy that is already running to open its window.
bool showRunningCopy(const QString& name) {
    QLocalSocket socket;
    socket.connectToServer(name);
    return socket.waitForConnected(500);
}

std::unique_ptr<Backend> makeBackend(bool demo) {
#ifdef VCPILOT_GUI_HAS_LIBVCPILOT
    if (!demo) return makeLibvcpilotBackend();
#else
    Q_UNUSED(demo)
#endif
    return makeDemoBackend();
}

}  // namespace

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName("vcpilot-gui");
    QApplication::setApplicationDisplayName("vcpilot");
    QApplication::setApplicationVersion(VCPILOT_GUI_VERSION);
    QApplication::setWindowIcon(QIcon(":/assets/vcpilot.png"));
    QApplication::setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle("FluentWinUI3");

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption background("background",
                                        "Only show the widgets, not the main window.");
    const QCommandLineOption demoOption("demo", "Use simulated monitors, and separate settings.");
    const QCommandLineOption configOption("config", "Folder for the settings.", "folder");
    parser.addOptions({background, demoOption, configOption});
    parser.process(application);

#ifdef VCPILOT_GUI_HAS_LIBVCPILOT
    const bool demo = parser.isSet(demoOption);
#else
    const bool demo = true;
#endif
    const auto name = demo ? QString("vcpilot-gui-demo") : QString("vcpilot-gui");
    const auto serverName = name + '-' + qEnvironmentVariable("USERNAME");
    if (showRunningCopy(serverName)) return 0;
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(serverName);
    server.listen(serverName);

    const auto folder =
        parser.isSet(configOption)
            ? parser.value(configOption)
            : QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + '/' + name;
    ConfigFile config(QDir(folder).filePath("settings.json"));

    QQmlEngine engine;
    MonitorService monitors(makeBackend(demo), config);
    WidgetManager widgets(config);
    App app(config, engine, demo);

    QObject::connect(&server, &QLocalServer::newConnection, &app, [&] {
        while (auto* socket = server.nextPendingConnection()) socket->deleteLater();
        app.showMainWindow();
    });
    QObject::connect(&widgets, &WidgetManager::editRequested, &app, &App::editWidget);
    QObject::connect(&widgets, &WidgetManager::firstWidgetSaved, &app,
                     [&] { app.setStartWithWindows(true); });
    const auto rescan = [&] { monitors.rescan(); };
    QObject::connect(&application, &QGuiApplication::screenAdded, &monitors, rescan);
    QObject::connect(&application, &QGuiApplication::screenRemoved, &monitors, rescan);

    widgets.showAll(engine);
    if (!parser.isSet(background)) app.showMainWindow();
    return QApplication::exec();
}
