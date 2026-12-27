#include "monitor.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <utility>

using namespace std::chrono_literals;

namespace {

constexpr std::chrono::seconds shortestPollGap = 4s;
constexpr std::chrono::seconds longestPollGap = 60s;
/// A monitor that is switching may still report the old input.
constexpr std::chrono::seconds settleTime = 8s;

}  // namespace

MonitorControl::MonitorControl(Monitor& monitor, Setting setting)
    : monitor_(monitor), setting_(setting), pollGap_(shortestPollGap) {
    retrySend_.setSingleShot(true);
    retrySend_.setInterval(2s);
    connect(&retrySend_, &QTimer::timeout, this, &MonitorControl::send);
    retryRead_.setSingleShot(true);
    connect(&retryRead_, &QTimer::timeout, this, &MonitorControl::refresh);
}

void MonitorControl::set(int value) {
    // An input switch is sent once: the monitor may obey and still not answer.
    want(value, setting_ == Setting::Input ? 1 : 2);
}

void MonitorControl::setPersistently(int value) { want(value, 4); }

void MonitorControl::want(int value, int attempts) {
    if (!supported_) return;
    if (value == shown_ && !busy() && value == confirmed_ && setting_ != Setting::Input) return;
    shown_ = value;
    wanted_ = value;
    attemptsLeft_ = attempts;
    nextPoll_.setRemainingTime(settleTime);
    retrySend_.stop();
    if (!sending_) send();
    emit changed();
}

void MonitorControl::send() {
    if (sending_ || !wanted_) return;
    const int value = *wanted_;
    wanted_.reset();
    sending_ = true;
    --attemptsLeft_;
    monitor_.run(
        this, [setting = setting_, value](Device& device) { return device.write(setting, value); },
        [this, value](const DeviceResult<void>& result) { onSent(value, result); });
}

void MonitorControl::onSent(int value, const DeviceResult<void>& result) {
    sending_ = false;
    if (result) {
        confirmed_ = value;
        monitor_.onSuccess();
    }
    if (wanted_) {
        send();  // the user has moved on, so an error with the old value does not matter
    } else if (!result) {
        const auto& error = result.error();
        if (error.kind == DeviceError::Kind::NoAnswer && attemptsLeft_ > 0) {
            wanted_ = value;
            retrySend_.start();
        } else {
            if (error.kind == DeviceError::Kind::NotSupported) supported_ = false;
            shown_ = confirmed_;
            monitor_.onFailure(error);
        }
    }
    emit changed();
}

void MonitorControl::refresh() {
    if (reading_ || !supported_) return;
    reading_ = true;
    retryRead_.stop();
    monitor_.run(
        this, [setting = setting_](Device& device) { return device.read(setting); },
        [this](const DeviceResult<int>& result) { onRead(result); });
}

void MonitorControl::poll() {
    if (reading_ || busy() || retryRead_.isActive() || !nextPoll_.hasExpired()) return;
    polling_ = true;
    refresh();
}

void MonitorControl::onRead(const DeviceResult<int>& result) {
    reading_ = false;
    if (std::exchange(polling_, false)) {
        pollGap_ = result ? shortestPollGap : std::min(pollGap_ * 2, longestPollGap);
        nextPoll_.setRemainingTime(pollGap_);
        if (!result && confirmed_ >= 0) return;  // the next poll tries again
    }
    if (result) {
        failedReads_ = 0;
        confirmed_ = *result;
        if (!busy()) shown_ = *result;  // do not pull a slider away from the user
        monitor_.onSuccess();
    } else if (result.error().kind == DeviceError::Kind::NotSupported) {
        supported_ = false;
    } else {
        static constexpr std::array waits{3s, 10s, 30s};
        if (result.error().kind == DeviceError::Kind::NoAnswer &&
            failedReads_ < static_cast<int>(waits.size())) {
            retryRead_.start(waits[static_cast<std::size_t>(failedReads_++)]);
        } else {
            failedReads_ = 0;
        }
        if (confirmed_ < 0) monitor_.onFailure(result.error());
    }
    emit changed();
}

Monitor::Monitor(std::unique_ptr<Device> device, QObject* parent)
    : QObject(parent),
      info_(device->info()),
      device_(std::make_shared<std::unique_ptr<Device>>(std::move(device))) {
    tryTimer_.setInterval(1s);
    connect(&tryTimer_, &QTimer::timeout, this, [this] {
        if (--trySecondsLeft_ == 0) {
            tryTimer_.stop();
            input_.setPersistently(inputBeforeTry_);
        }
        emit tryChanged();
    });
    refresh();
}

void Monitor::setName(const QString& name) {
    if (name == name_) return;
    name_ = name;
    emit nameChanged();
}

void Monitor::refresh() {
    for (auto* control : {&brightness_, &contrast_, &volume_, &input_}) control->refresh();
}

void Monitor::tryInput(int input, int seconds) {
    if (trySecondsLeft_ == 0) {
        if (input_.value() < 0 || input_.busy()) return;
        inputBeforeTry_ = input_.value();
    }
    trySecondsLeft_ = seconds;
    tryTimer_.start();
    input_.set(input);
    emit tryChanged();
}

void Monitor::keepInput() {
    tryTimer_.stop();
    trySecondsLeft_ = 0;
    emit tryChanged();
}

void Monitor::setDisconnected() {
    if (!connected_) return;
    connected_ = false;
    setProblem({});
    emit connectedChanged();
}

void Monitor::reconnect(std::unique_ptr<Device> device) {
    worker_.post([slot = device_, fresh = std::make_shared<std::unique_ptr<Device>>(
                                      std::move(device))] { *slot = std::move(*fresh); });
    if (!connected_) {
        connected_ = true;
        emit connectedChanged();
    }
    refresh();
}

void Monitor::onSuccess() { setProblem({}); }

void Monitor::onFailure(const DeviceError& error) {
    switch (error.kind) {
        case DeviceError::Kind::NotSupported:
            setProblem(tr("This monitor does not offer that setting."));
            break;
        case DeviceError::Kind::NoAnswer:
            setProblem(tr("Not answering right now. This usually passes, try again in a moment."));
            break;
        case DeviceError::Kind::Gone: emit gone(); break;
        case DeviceError::Kind::Other: setProblem(error.details); break;
    }
}

void Monitor::setProblem(const QString& problem) {
    if (problem == problem_) return;
    problem_ = problem;
    emit problemChanged();
}
