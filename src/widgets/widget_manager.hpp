#pragma once

#include "desktop_layer.hpp"

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantList>

class ConfigFile;
class QQuickWindow;
class QScreen;

/// The user's widgets and their windows on the desktop. Known in QML as
/// "Widgets".
class WidgetManager : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Widgets)
    QML_SINGLETON
    /// All widgets, in the format described in widget_config.hpp.
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged FINAL)

public:
    explicit WidgetManager(ConfigFile& config);
    ~WidgetManager() override;
    static WidgetManager* create(QQmlEngine*, QJSEngine*);

    /// Creates the windows. Call once, when the engine is ready.
    void showAll(QQmlEngine& engine);

    QVariantList list() const;
    /// A new widget to edit. It only exists once it is saved.
    Q_INVOKABLE QVariantMap draft(const QString& templateName, const QString& monitor,
                                  int currentInput) const;
    Q_INVOKABLE QVariantMap get(const QString& id) const;
    /// Adds the widget, or replaces the one with the same ID.
    Q_INVOKABLE void save(const QVariantMap& widget);
    Q_INVOKABLE void duplicate(const QString& id);
    Q_INVOKABLE void remove(const QString& id);
    /// Changes one top-level value, for example "visible".
    Q_INVOKABLE void change(const QString& id, const QString& key, const QVariant& value);

    // Called by a widget window while the user drags it.
    Q_INVOKABLE void beginDrag(const QString& id);
    Q_INVOKABLE void drag();
    Q_INVOKABLE void endDrag();
    /// The menu for a right click on a widget.
    Q_INVOKABLE void showMenu(const QString& id);

signals:
    void listChanged();
    void editRequested(const QString& id);
    /// The user added their first widget.
    void firstWidgetSaved();

private:
    int indexOf(const QString& id) const;
    void put(const QJsonObject& widget);
    void store();
    void syncWindow(const QJsonObject& widget);
    QQuickWindow* createWindow(const QJsonObject& widget);
    void closeWindow(const QString& id);
    void recreateWindows();
    void placeWindow(const QString& id);
    void placeAll();
    void watch(QScreen* screen);
    QList<QRect> otherWindows(const QString& id) const;

    ConfigFile& config_;
    QQmlEngine* engine_ = nullptr;
    QList<QJsonObject> widgets_;
    QHash<QString, QPointer<QQuickWindow>> windows_;
    DesktopLayer desktop_;
    QTimer placeSoon_;
    QString dragged_;
    QPoint grabbedAt_;
};
