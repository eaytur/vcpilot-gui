#include "app.hpp"

#include "autostart.hpp"
#include "config_file.hpp"

#include <QGuiApplication>
#include <QIcon>
#include <QMenu>
#include <QQmlComponent>
#include <QQuickWindow>
#include <QStyleHints>

namespace {
App* instance = nullptr;
}

App::App(ConfigFile& config, QQmlEngine& engine, bool demo)
    : config_(config), engine_(engine), demo_(demo), trayMenu_(std::make_unique<QMenu>()) {
    instance = this;
    applyTheme();
    // The program may have been moved to another folder.
    if (canStartWithWindows() && autostart::isEnabled()) autostart::setEnabled(true);

    connect(trayMenu_->addAction(tr("Open")), &QAction::triggered, this, &App::showMainWindow);
    trayMenu_->addSeparator();
    connect(trayMenu_->addAction(tr("Quit")), &QAction::triggered, qApp, &QCoreApplication::quit);
    tray_.setIcon(QGuiApplication::windowIcon());
    tray_.setToolTip(QGuiApplication::applicationDisplayName());
    tray_.setContextMenu(trayMenu_.get());
    connect(&tray_, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger) showMainWindow();
            });
    tray_.show();
}

App::~App() { delete window_; }

App* App::create(QQmlEngine*, QJSEngine*) {
    QJSEngine::setObjectOwnership(instance, QJSEngine::CppOwnership);
    return instance;
}

QString App::version() const { return QCoreApplication::applicationVersion(); }

bool App::canStartWithWindows() const { return autostart::isAvailable() && !demo_; }

bool App::startWithWindows() const { return canStartWithWindows() && autostart::isEnabled(); }

void App::setStartWithWindows(bool on) {
    if (!canStartWithWindows() || on == startWithWindows()) return;
    autostart::setEnabled(on);
    emit startWithWindowsChanged();
}

QString App::theme() const { return config_.value("theme").toString("auto"); }

void App::setTheme(const QString& theme) {
    if (theme == this->theme()) return;
    config_.setValue("theme", theme);
    applyTheme();
    emit themeChanged();
}

void App::applyTheme() {
    const auto theme = this->theme();
    auto* hints = QGuiApplication::styleHints();
    if (theme == "light") hints->setColorScheme(Qt::ColorScheme::Light);
    else if (theme == "dark") hints->setColorScheme(Qt::ColorScheme::Dark);
    else hints->unsetColorScheme();
}

void App::showMainWindow() {
    if (!window_) {
        QQmlComponent component(&engine_, "VcpilotGui", "Main");
        window_ = qobject_cast<QQuickWindow*>(component.create());
        if (!window_) {
            qCritical("%s", qPrintable(component.errorString()));
            return;
        }
        QJSEngine::setObjectOwnership(window_, QJSEngine::CppOwnership);
    }
    window_->setVisible(true);
    if (window_->windowStates() & Qt::WindowMinimized) window_->showNormal();
    window_->raise();
    window_->requestActivate();
}

void App::mainWindowClosed() {
    // Removing the window frees most of the memory while only widgets show.
    if (window_) window_->deleteLater();
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        QCoreApplication::quit();  // there would be no way to open it again
        return;
    }
    if (!config_.value("trayHintShown").toBool()) {
        config_.setValue("trayHintShown", true);
        tray_.showMessage(QGuiApplication::applicationDisplayName(),
                          tr("Your widgets keep running. Open or quit the app from this icon."));
    }
}

void App::editWidget(const QString& id) {
    showMainWindow();
    if (window_) QMetaObject::invokeMethod(window_, "editWidget", Q_ARG(QString, id));
}
