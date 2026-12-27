#include "device.hpp"

#include <QThread>

#include <functional>
#include <map>
#include <mutex>
#include <utility>

namespace {

struct DemoState {
    std::mutex mutex;
    std::map<Setting, int> values;
    int commands = 0;
    int failEvery = 0;  ///< Every n-th command gets no answer. 0 means never.
};

class DemoDevice final : public Device {
public:
    DemoDevice(DeviceInfo info, std::shared_ptr<DemoState> state)
        : info_(std::move(info)), state_(std::move(state)) {}

    DeviceInfo info() const override { return info_; }

    DeviceResult<int> read(Setting setting) override {
        return talk(setting).transform([](int& value) { return int{value}; });
    }

    DeviceResult<void> write(Setting setting, int value) override {
        return talk(setting).transform([value](int& stored) { stored = value; });
    }

private:
    DeviceResult<std::reference_wrapper<int>> talk(Setting setting) {
        QThread::msleep(40);  // about as slow as a real monitor
        const std::lock_guard lock(state_->mutex);
        const auto found = state_->values.find(setting);
        if (found == state_->values.end()) {
            return std::unexpected(DeviceError{DeviceError::Kind::NotSupported, {}});
        }
        if (state_->failEvery > 0 && ++state_->commands % state_->failEvery == 0) {
            QThread::msleep(1200);
            return std::unexpected(DeviceError{DeviceError::Kind::NoAnswer, {}});
        }
        return std::ref(found->second);
    }

    DeviceInfo info_;
    std::shared_ptr<DemoState> state_;
};

class DemoBackend final : public Backend {
public:
    DemoBackend() {
        using enum Setting;
        add({"DEMO-27", "Demo 27 inch", false},
            {{Brightness, 70}, {Contrast, 75}, {Volume, 30}, {Input, 0x0F}}, 9);
        add({"DEMO-24", "Demo 24 inch", false}, {{Brightness, 55}, {Contrast, 60}, {Input, 0x0F}},
            0);
        add({"DEMO-LAPTOP", "Laptop screen", true}, {{Brightness, 80}}, 0);
    }

    DeviceResult<DeviceList> list() override {
        DeviceList devices;
        for (const auto& [info, state] : monitors_) {
            devices.push_back(std::make_unique<DemoDevice>(info, state));
        }
        return devices;
    }

private:
    void add(DeviceInfo info, std::map<Setting, int> values, int failEvery) {
        auto state = std::make_shared<DemoState>();
        state->values = std::move(values);
        state->failEvery = failEvery;
        monitors_.emplace_back(std::move(info), std::move(state));
    }

    std::vector<std::pair<DeviceInfo, std::shared_ptr<DemoState>>> monitors_;
};

}  // namespace

std::unique_ptr<Backend> makeDemoBackend() { return std::make_unique<DemoBackend>(); }
