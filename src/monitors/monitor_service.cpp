#include "monitor_service.hpp"

#include "app/config_file.hpp"

#include <QJsonObject>

#include <algorithm>
#include <chrono>

using namespace std::chrono_literals;

namespace {

MonitorService* instance = nullptr;

struct InputSource {
    int value;
    const char* name;
};

// The numbers come from the MCCS standard for monitors.
constexpr InputSource inputSources[] = {
    {0x0F, "DisplayPort 1"}, {0x10, "DisplayPort 2"}, {0x11, "HDMI 1"},
    {0x12, "HDMI 2"},        {0x1B, "USB-C"},         {0x03, "DVI 1"},
    {0x04, "DVI 2"},         {0x01, "VGA 1"},         {0x02, "VGA 2"},
};

}  // namespace

MonitorService::MonitorService(std::unique_ptr<Backend> backend, ConfigFile& config)
    : config_(config), backend_(std::move(backend)) {
    instance = this;
    connect(&power_, &DisplayPower::changed, this, &MonitorService::awakeChanged);
    rescanSoon_.setSingleShot(true);
    connect(&rescanSoon_, &QTimer::timeout, this, &MonitorService::rescan);
    rescan();
}

MonitorService* MonitorService::create(QQmlEngine*, QJSEngine*) {
    QJSEngine::setObjectOwnership(instance, QJSEngine::CppOwnership);
    return instance;
}

QList<QObject*> MonitorService::list() const {
    QList<QObject*> connected;
    for (const auto& monitor : monitors_) {
        if (monitor->connected()) connected.append(monitor.get());
    }
    return connected;
}

QVariantList MonitorService::commonInputs() const {
    QVariantList inputs;
    for (const auto& source : inputSources) {
        inputs.append(
            QVariantMap{{"name", QString::fromLatin1(source.name)}, {"value", source.value}});
    }
    return inputs;
}

void MonitorService::rescan() {
    if (scanning_) {
        scanAgain_ = true;
        return;
    }
    scanning_ = true;
    emit scanningChanged();
    worker_.post([this, backend = backend_] {
        auto result = std::make_shared<DeviceResult<DeviceList>>(backend->list());
        QMetaObject::invokeMethod(
            this, [this, result] { onScanned(*result); }, Qt::QueuedConnection);
    });
}

void MonitorService::onScanned(DeviceResult<DeviceList>& result) {
    scanning_ = false;
    if (!result) {
        problem_ = result.error().details;
        if (++failedScans_ <= 3) rescanSoon_.start(5s);
        emit scanningChanged();
        return;
    }
    problem_.clear();
    failedScans_ = 0;

    std::vector<Monitor*> found;
    auto names = config_.value("monitorNames").toObject();
    auto models = config_.value("monitorModels").toObject();
    for (auto& device : *result) {
        const auto info = device->info();
        const auto known = std::ranges::find(monitors_, info.id, [](auto& m) { return m->id(); });
        if (known != monitors_.end()) {
            found.push_back(known->get());
            (*known)->reconnect(std::move(device));
            continue;
        }
        auto monitor = std::make_unique<Monitor>(std::move(device));
        monitor->setName(names.value(info.id).toString());
        connect(monitor.get(), &Monitor::gone, this, [this] {
            if (!rescanSoon_.isActive()) rescanSoon_.start(2s);
        });
        models[info.id] = info.model;
        found.push_back(monitor.get());
        monitors_.push_back(std::move(monitor));
    }
    for (const auto& monitor : monitors_) {
        if (std::ranges::find(found, monitor.get()) == found.end()) monitor->setDisconnected();
    }
    config_.setValue("monitorModels", models);

    emit scanningChanged();
    emit listChanged();
    if (std::exchange(scanAgain_, false)) rescan();
}

QList<QObject*> MonitorService::resolve(const QString& target) const {
    auto monitors = list();
    if (target == "all") return monitors;
    monitors.removeIf([&](QObject* m) { return static_cast<Monitor*>(m)->id() != target; });
    return monitors;
}

QString MonitorService::nameOf(const QString& target) const {
    if (target == "all") return tr("All monitors");
    if (target.isEmpty()) return tr("No monitor chosen");
    for (const auto* key : {"monitorNames", "monitorModels"}) {
        const auto name = config_.value(key).toObject().value(target).toString();
        if (!name.isEmpty()) return name;
    }
    return target;
}

void MonitorService::rename(const QString& id, const QString& name) {
    auto names = config_.value("monitorNames").toObject();
    const auto trimmed = name.trimmed();
    if (trimmed.isEmpty()) names.remove(id);
    else names[id] = trimmed;
    config_.setValue("monitorNames", names);
    for (const auto& monitor : monitors_) {
        if (monitor->id() == id) monitor->setName(trimmed);
    }
}

QString MonitorService::inputName(int input) const {
    for (const auto& source : inputSources) {
        if (source.value == input) return QString::fromLatin1(source.name);
    }
    return tr("Input %1").arg(input);
}
