#pragma once

#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QSystemTrayIcon>

#include <memory>

class ConfigFile;
class QMenu;
class QQuickWindow;

/// Settings of the app itself, its main window and its tray icon. Known in QML
/// as "App".
class App : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString version READ version CONSTANT FINAL)
    /// Simulated monitors, see --demo.
    Q_PROPERTY(bool demo READ demo CONSTANT FINAL)
    Q_PROPERTY(bool canStartWithWindows READ canStartWithWindows CONSTANT FINAL)
    Q_PROPERTY(bool startWithWindows READ startWithWindows WRITE setStartWithWindows NOTIFY
                   startWithWindowsChanged FINAL)
    /// "auto", "light" or "dark".
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged FINAL)

public:
    App(ConfigFile& config, QQmlEngine& engine, bool demo);
    ~App() override;
    static App* create(QQmlEngine*, QJSEngine*);

    QString version() const;
    bool demo() const { return demo_; }
    bool canStartWithWindows() const;
    bool startWithWindows() const;
    void setStartWithWindows(bool on);
    QString theme() const;
    void setTheme(const QString& theme);

    /// Opens the main window, or brings it to the front.
    Q_INVOKABLE void showMainWindow();
    /// Called when the user closes the main window. The widgets stay.
    Q_INVOKABLE void mainWindowClosed();
    void editWidget(const QString& id);

signals:
    void startWithWindowsChanged();
    void themeChanged();

private:
    void applyTheme();

    ConfigFile& config_;
    QQmlEngine& engine_;
    const bool demo_;
    QPointer<QQuickWindow> window_;
    std::unique_ptr<QMenu> trayMenu_;
    QSystemTrayIcon tray_;
};
