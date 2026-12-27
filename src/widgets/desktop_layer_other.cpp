#include "desktop_layer.hpp"

struct DesktopLayer::Impl {};

DesktopLayer::DesktopLayer() = default;
DesktopLayer::~DesktopLayer() = default;
void DesktopLayer::attach(QWindow&) {}
