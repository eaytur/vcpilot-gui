#include "widget_manager.hpp"

#include "app/config_file.hpp"
#include "placement.hpp"
#include "widget_config.hpp"

#include <QCursor>
#include <QGuiApplication>
#include <QJsonArray>
#include <QMenu>
#include <QQmlComponent>
#include <QQuickWindow>
#include <QScreen>
#include <QUuid>

#include <algorithm>
#include <chrono>

using namespace std::chrono_literals;

namespace {

WidgetManager* instance = nullptr;

/// Stays the same between restarts, unlike the order of the screens.
QString screenId(const QScreen& screen) {
    const QStringList parts{screen.manufacturer(), screen.model(), screen.serialNumber()};
    const auto id = parts.join('|');
    return id == "||" ? screen.name() : id;
}

QScreen* findScreen(const QString& id) {
    for (auto* screen : QGuiApplication::screens()) {
        if (screenId(*screen) == id) return screen;
    }
    return nullptr;
}

Qt::WindowFlags windowFlags(const QJsonObject& widget) {
    return Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint |
           (widget["onTop"].toBool() ? Qt::WindowStaysOnTopHint : Qt::WindowStaysOnBottomHint);
}

}  // namespace

WidgetManager::WidgetManager(ConfigFile& config) : config_(config) {
    instance = this;
    for (const auto& widget : config_.value("widgets").toArray()) {
        widgets_.append(normalizeWidget(widget.toObject()));
    }
    // After login or when a monitor wakes up, screens arrive one by one.
    placeSoon_.setSingleShot(true);
    placeSoon_.setInterval(500ms);
    connect(&placeSoon_, &QTimer::timeout, this, &WidgetManager::placeAll);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, [this](QScreen* screen) {
        watch(screen);
        placeSoon_.start();
    });
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this] { placeSoon_.start(); });
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, [this] { placeSoon_.start(); });
    for (auto* screen : QGuiApplication::screens()) watch(screen);
    connect(&desktop_, &DesktopLayer::restarted, this, &WidgetManager::recreateWindows);
}

WidgetManager::~WidgetManager() {
    for (const auto& window : std::as_const(windows_)) delete window.data();
}

WidgetManager* WidgetManager::create(QQmlEngine*, QJSEngine*) {
    QJSEngine::setObjectOwnership(instance, QJSEngine::CppOwnership);
    return instance;
}

void WidgetManager::watch(QScreen* screen) {
    connect(screen, &QScreen::availableGeometryChanged, this, [this] { placeSoon_.start(); });
}

void WidgetManager::showAll(QQmlEngine& engine) {
    engine_ = &engine;
    const auto widgets = widgets_;  // syncWindow() may store a new place
    for (const auto& widget : widgets) syncWindow(widget);
}

QVariantList WidgetManager::list() const {
    QVariantList list;
    for (const auto& widget : widgets_) list.append(widget.toVariantMap());
    return list;
}

QVariantMap WidgetManager::draft(const QString& templateName, const QString& monitor,
                                 int currentInput) const {
    return widgetFromTemplate(templateName, monitor, currentInput).toVariantMap();
}

QVariantMap WidgetManager::get(const QString& id) const {
    const int index = indexOf(id);
    return index < 0 ? QVariantMap{} : widgets_[index].toVariantMap();
}

int WidgetManager::indexOf(const QString& id) const {
    const auto found = std::ranges::find(
        widgets_, id, [](const QJsonObject& widget) { return widget["id"].toString(); });
    return found == widgets_.end() ? -1 : static_cast<int>(found - widgets_.begin());
}

void WidgetManager::save(const QVariantMap& widget) {
    auto valid = normalizeWidget(QJsonObject::fromVariantMap(widget));
    // The widget may have been moved or hidden while its editor was open.
    if (const int index = indexOf(valid["id"].toString()); index >= 0) {
        for (const auto* key : {"place", "visible", "locked", "onTop"}) {
            if (widgets_[index].contains(key)) valid[key] = widgets_[index][key];
        }
    }
    const bool first = widgets_.isEmpty();
    put(valid);
    if (first) emit firstWidgetSaved();
}

void WidgetManager::duplicate(const QString& id) {
    const int index = indexOf(id);
    if (index < 0) return;
    auto copy = widgets_[index];
    copy["id"] = QUuid::createUuid().toString(QUuid::WithoutBraces);
    copy["name"] = tr("%1 (copy)").arg(copy["name"].toString());
    copy.remove("place");
    put(copy);
}

void WidgetManager::remove(const QString& id) {
    const int index = indexOf(id);
    if (index < 0) return;
    widgets_.removeAt(index);
    closeWindow(id);
    store();
}

void WidgetManager::change(const QString& id, const QString& key, const QVariant& value) {
    const int index = indexOf(id);
    if (index < 0) return;
    auto widget = widgets_[index];
    widget[key] = QJsonValue::fromVariant(value);
    put(normalizeWidget(widget));
}

void WidgetManager::put(const QJsonObject& widget) {
    if (const int index = indexOf(widget["id"].toString()); index >= 0) {
        widgets_[index] = widget;
    } else {
        widgets_.append(widget);
    }
    store();
    syncWindow(widget);
}

void WidgetManager::store() {
    QJsonArray array;
    for (const auto& widget : std::as_const(widgets_)) array.append(widget);
    if (!config_.setValue("widgets", array)) qWarning("The widgets could not be saved.");
    emit listChanged();
}

void WidgetManager::syncWindow(const QJsonObject& widget) {
    if (!engine_) return;
    const auto id = widget["id"].toString();
    if (!widget["visible"].toBool()) {
        closeWindow(id);
        return;
    }
    const bool onTop = widget["onTop"].toBool();
    if (auto* window = windows_.value(id).data();
        window && window->flags().testFlag(Qt::WindowStaysOnTopHint) == onTop) {
        window->setProperty("config", widget.toVariantMap());
        return;
    }
    closeWindow(id);  // changing the layer needs a new window
    if (auto* window = createWindow(widget)) {
        windows_[id] = window;
        placeWindow(id);
        window->show();
        if (!onTop) desktop_.attach(*window);  // showing a window resets its owner
    }
}

QQuickWindow* WidgetManager::createWindow(const QJsonObject& widget) {
    QQmlComponent component(engine_, "VcpilotGui", "WidgetWindow");
    auto* object = component.createWithInitialProperties({{"config", widget.toVariantMap()}});
    auto* window = qobject_cast<QQuickWindow*>(object);
    if (!window) {
        qWarning("%s", qPrintable(component.errorString()));
        delete object;
        return nullptr;
    }
    QJSEngine::setObjectOwnership(window, QJSEngine::CppOwnership);
    window->setFlags(windowFlags(widget));
    const auto id = widget["id"].toString();
    const auto place = [this, id] { placeWindow(id); };
    connect(window, &QWindow::widthChanged, this, place);
    connect(window, &QWindow::heightChanged, this, place);
    return window;
}

void WidgetManager::closeWindow(const QString& id) {
    if (id == dragged_) dragged_.clear();
    if (auto window = windows_.take(id)) {
        window->hide();
        window->deleteLater();  // the call may come from the window itself
    }
}

void WidgetManager::recreateWindows() {
    const auto ids = windows_.keys();
    for (const auto& id : ids) closeWindow(id);
    if (engine_) showAll(*engine_);
}

void WidgetManager::placeWindow(const QString& id) {
    const auto window = windows_.value(id);
    const int index = indexOf(id);
    if (!window || index < 0 || id == dragged_) return;

    auto* primary = QGuiApplication::primaryScreen();
    if (!primary) return;  // happens briefly while all monitors are asleep

    if (!widgets_[index].contains("place")) {
        const auto area = primary->availableGeometry();
        const QRect spot(freeSpot(window->size(), area, otherWindows(id)), window->size());
        widgets_[index]["place"] = toJson(placeOf(spot, area, screenId(*primary)));
        store();
    }
    // While its screen is missing, the widget moves to the main one. The
    // stored place stays as it is, so the widget goes back later.
    const auto place = placeFromJson(widgets_[index]["place"].toObject());
    auto* screen = findScreen(place.screen);
    if (!screen) screen = primary;
    window->setPosition(positionFor(place, window->size(), screen->availableGeometry()));
}

void WidgetManager::placeAll() {
    const auto ids = windows_.keys();
    for (const auto& id : ids) placeWindow(id);
}

QList<QRect> WidgetManager::otherWindows(const QString& id) const {
    QList<QRect> others;
    for (auto it = windows_.begin(); it != windows_.end(); ++it) {
        if (it.key() != id && it.value()) others.append(it.value()->geometry());
    }
    return others;
}

void WidgetManager::beginDrag(const QString& id) {
    const auto window = windows_.value(id);
    if (!window) return;
    dragged_ = id;
    grabbedAt_ = QCursor::pos() - window->position();
}

void WidgetManager::drag() {
    const auto window = windows_.value(dragged_);
    if (!window) return;
    const auto cursor = QCursor::pos();
    auto* screen = QGuiApplication::screenAt(cursor);
    if (!screen) return;
    const QRect wanted(cursor - grabbedAt_, window->size());
    window->setPosition(snapped(wanted, screen->availableGeometry(), otherWindows(dragged_)));
}

void WidgetManager::endDrag() {
    const auto id = std::exchange(dragged_, {});
    const auto window = windows_.value(id);
    const int index = indexOf(id);
    if (!window || index < 0) return;
    auto* screen = QGuiApplication::screenAt(window->geometry().center());
    if (!screen) screen = QGuiApplication::primaryScreen();
    widgets_[index]["place"] =
        toJson(placeOf(window->geometry(), screen->availableGeometry(), screenId(*screen)));
    store();
}

void WidgetManager::showMenu(const QString& id) {
    const auto widget = get(id);
    if (widget.isEmpty()) return;
    auto* menu = new QMenu;
    menu->setAttribute(Qt::WA_DeleteOnClose);
    connect(menu->addAction(tr("Edit…")), &QAction::triggered, this,
            [this, id] { emit editRequested(id); });
    menu->addSeparator();
    const auto addSwitch = [&](const QString& text, const QString& key) {
        auto* action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(widget[key].toBool());
        connect(action, &QAction::triggered, this,
                [this, id, key](bool on) { change(id, key, on); });
    };
    addSwitch(tr("Lock position"), "locked");
    addSwitch(tr("Keep above other windows"), "onTop");
    menu->addSeparator();
    connect(menu->addAction(tr("Hide")), &QAction::triggered, this,
            [this, id] { change(id, "visible", false); });
    menu->popup(QCursor::pos());
}
