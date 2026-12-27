#include "display_power.hpp"

// clang-format off
#include <initguid.h>  // first, so that the GUID below is defined here
#include <windows.h>
#include <powrprof.h>
// clang-format on

#include <functional>

struct DisplayPower::Impl {
    std::function<void(bool)> report;
    HPOWERNOTIFY registration = nullptr;

    /// Windows calls this on a thread of its own.
    static ULONG CALLBACK onChange(PVOID context, ULONG type, PVOID data) {
        if (type != PBT_POWERSETTINGCHANGE) return ERROR_SUCCESS;
        const auto& change = *static_cast<const POWERBROADCAST_SETTING*>(data);
        if (change.PowerSetting == GUID_CONSOLE_DISPLAY_STATE) {
            constexpr BYTE off = 0;
            static_cast<const Impl*>(context)->report(change.Data[0] != off);
        }
        return ERROR_SUCCESS;
    }
};

DisplayPower::DisplayPower() : impl_(std::make_unique<Impl>()) {
    impl_->report = [this](bool on) {
        QMetaObject::invokeMethod(this, [this, on] { setOn(on); }, Qt::QueuedConnection);
    };
    DEVICE_NOTIFY_SUBSCRIBE_PARAMETERS callback{&Impl::onChange, impl_.get()};
    PowerSettingRegisterNotification(&GUID_CONSOLE_DISPLAY_STATE, DEVICE_NOTIFY_CALLBACK, &callback,
                                     &impl_->registration);
}

DisplayPower::~DisplayPower() {
    if (impl_->registration) PowerSettingUnregisterNotification(impl_->registration);
}

void DisplayPower::setOn(bool on) {
    if (on == on_) return;
    on_ = on;
    emit changed();
}
