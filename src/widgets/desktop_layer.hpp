#pragma once

#include <QObject>

#include <memory>

class QWindow;

/// Keeps windows on the desktop, also when the user presses Win+D to show it.
/// Does nothing on systems other than Windows.
class DesktopLayer : public QObject {
    Q_OBJECT

public:
    DesktopLayer();
    ~DesktopLayer() override;

    void attach(QWindow& window);

signals:
    /// Windows Explorer restarted, for example after a crash. That destroys
    /// attached windows, so they must be created again.
    void restarted();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
