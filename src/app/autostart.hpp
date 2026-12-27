#pragma once

/// Starting the app when the user signs in to Windows.
namespace autostart {

bool isAvailable();
bool isEnabled();
void setEnabled(bool enabled);

}  // namespace autostart
