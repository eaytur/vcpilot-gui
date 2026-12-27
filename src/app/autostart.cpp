#include "autostart.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

#ifdef Q_OS_WIN

namespace {

constexpr auto key = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto name = "vcpilot-gui";

}  // namespace

bool autostart::isAvailable() { return true; }

bool autostart::isEnabled() { return QSettings(key, QSettings::NativeFormat).contains(name); }

void autostart::setEnabled(bool enabled) {
    QSettings run(key, QSettings::NativeFormat);
    if (enabled) {
        const auto program = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        run.setValue(name, QString("\"%1\" --background").arg(program));
    } else {
        run.remove(name);
    }
}

#else

bool autostart::isAvailable() { return false; }
bool autostart::isEnabled() { return false; }
void autostart::setEnabled(bool) {}

#endif
