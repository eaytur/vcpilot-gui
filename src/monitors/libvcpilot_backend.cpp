#include "device.hpp"

#include <vcpilot/vcpilot.hpp>

#include <cstdint>
#include <type_traits>
#include <utility>

namespace {

DeviceError convert(const vcpilot::Error& error) {
    using vcpilot::Errc;
    using Kind = DeviceError::Kind;
    Kind kind = Kind::Other;
    switch (error.code) {
        case Errc::not_supported: kind = Kind::NotSupported; break;
        case Errc::monitor_gone: kind = Kind::Gone; break;
        case Errc::communication_failed: kind = Kind::NoAnswer; break;
        default: break;
    }
    return {kind, QString::fromStdString(error.message)};
}

template <class T>
DeviceResult<T> convert(const vcpilot::Result<T>& result) {
    if (!result) return std::unexpected(convert(result.error()));
    if constexpr (std::is_void_v<T>) return {};
    else return *result;
}

class LibvcpilotDevice final : public Device {
public:
    explicit LibvcpilotDevice(vcpilot::Monitor monitor) : monitor_(std::move(monitor)) {}

    DeviceInfo info() const override {
        const auto& info = monitor_.info();
        return {.id = QString::fromStdString(info.id),
                .model = QString::fromStdString(info.model),
                .builtIn = info.kind == vcpilot::MonitorKind::built_in};
    }

    DeviceResult<int> read(Setting setting) override {
        switch (setting) {
            case Setting::Brightness: return convert(monitor_.brightness());
            case Setting::Contrast: return convert(monitor_.contrast());
            case Setting::Volume: return convert(monitor_.volume());
            case Setting::Input:
                return convert(monitor_.input()).transform([](std::uint8_t v) { return int{v}; });
        }
        std::unreachable();
    }

    DeviceResult<void> write(Setting setting, int value) override {
        switch (setting) {
            case Setting::Brightness: return convert(monitor_.set_brightness(value));
            case Setting::Contrast: return convert(monitor_.set_contrast(value));
            case Setting::Volume: return convert(monitor_.set_volume(value));
            case Setting::Input:
                return convert(monitor_.set_input(static_cast<std::uint8_t>(value)));
        }
        std::unreachable();
    }

private:
    vcpilot::Monitor monitor_;
};

class LibvcpilotBackend final : public Backend {
public:
    DeviceResult<DeviceList> list() override {
        auto monitors = vcpilot::list_monitors();
        if (!monitors) return std::unexpected(convert(monitors.error()));
        DeviceList devices;
        for (auto& monitor : *monitors) {
            devices.push_back(std::make_unique<LibvcpilotDevice>(std::move(monitor)));
        }
        return devices;
    }
};

}  // namespace

std::unique_ptr<Backend> makeLibvcpilotBackend() { return std::make_unique<LibvcpilotBackend>(); }
