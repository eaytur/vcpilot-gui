#pragma once

#include <QObject>

#include <memory>

/// Tells whether Windows has turned the screens off to save power. On other
/// systems they always count as on.
class DisplayPower : public QObject {
    Q_OBJECT

public:
    DisplayPower();
    ~DisplayPower() override;

    bool isOn() const { return on_; }

signals:
    void changed();

private:
    void setOn(bool on);

    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool on_ = true;
};
