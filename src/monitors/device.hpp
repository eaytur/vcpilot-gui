#pragma once

#include <QString>

#include <expected>
#include <memory>
#include <vector>

// What the app needs from a monitor. The rest of the app only sees these
// types, so it can run with simulated monitors as well.

enum class Setting { Brightness, Contrast, Volume, Input };

struct DeviceError {
    enum class Kind { NotSupported, Gone, NoAnswer, Other };
    Kind kind;
    QString details;
};

template <class T>
using DeviceResult = std::expected<T, DeviceError>;

struct DeviceInfo {
    QString id;
    QString model;
    bool builtIn = false;
};

/// All calls block, so they must not be made from the UI thread.
class Device {
public:
    virtual ~Device() = default;
    virtual DeviceInfo info() const = 0;
    /// Percent, or the input number for Setting::Input.
    virtual DeviceResult<int> read(Setting setting) = 0;
    virtual DeviceResult<void> write(Setting setting, int value) = 0;
};

using DeviceList = std::vector<std::unique_ptr<Device>>;

class Backend {
public:
    virtual ~Backend() = default;
    virtual DeviceResult<DeviceList> list() = 0;
};

std::unique_ptr<Backend> makeDemoBackend();
#ifdef VCPILOT_GUI_HAS_LIBVCPILOT
std::unique_ptr<Backend> makeLibvcpilotBackend();
#endif
