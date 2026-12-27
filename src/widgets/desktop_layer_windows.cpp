#include "desktop_layer.hpp"

#include <QWindow>

#include <windows.h>

// "Show desktop" hides every normal window. Windows owned by the desktop
// itself ("Progman") stay visible. This is not documented by Microsoft, but
// other widget programs rely on it too. If it ever stops working, the widgets
// are still there, they just hide with the other windows.

struct DesktopLayer::Impl {
    HWND listener = nullptr;
};

namespace {

const UINT explorerStarted = RegisterWindowMessageW(L"TaskbarCreated");

LRESULT CALLBACK listen(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == explorerStarted) {
        auto* layer = reinterpret_cast<DesktopLayer*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (layer) QMetaObject::invokeMethod(layer, &DesktopLayer::restarted, Qt::QueuedConnection);
    }
    return DefWindowProcW(window, message, w, l);
}

}  // namespace

DesktopLayer::DesktopLayer() : impl_(std::make_unique<Impl>()) {
    WNDCLASSW type{};
    type.lpfnWndProc = listen;
    type.hInstance = GetModuleHandleW(nullptr);
    type.lpszClassName = L"vcpilot-gui-listener";
    RegisterClassW(&type);
    // The message is only sent to top-level windows, so this is a hidden one.
    impl_->listener = CreateWindowExW(0, type.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr,
                                      nullptr, type.hInstance, nullptr);
    if (impl_->listener) {
        SetWindowLongPtrW(impl_->listener, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }
}

DesktopLayer::~DesktopLayer() {
    if (impl_->listener) DestroyWindow(impl_->listener);
}

void DesktopLayer::attach(QWindow& window) {
    if (const HWND desktop = FindWindowW(L"Progman", nullptr)) {
        SetWindowLongPtrW(reinterpret_cast<HWND>(window.winId()), GWLP_HWNDPARENT,
                          reinterpret_cast<LONG_PTR>(desktop));
    }
}
