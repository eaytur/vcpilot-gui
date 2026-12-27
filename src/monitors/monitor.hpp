#pragma once

#include "device.hpp"
#include "worker.hpp"

#include <QtQmlIntegration/qqmlintegration.h>
#include <QDeadlineTimer>
#include <QObject>
#include <QTimer>

#include <chrono>
#include <functional>
#include <memory>
#include <optional>

class Monitor;

/// One setting of one monitor, for example its brightness. Never blocks:
/// set() shows the new value at once and sends it in the background. While a
/// command is on its way, only the newest value is kept, so dragging a slider
/// does not pile up commands.
class MonitorControl : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Get it from a Monitor")
    /// Percent, or the input number. -1 until the monitor has answered.
    Q_PROPERTY(int value READ value NOTIFY changed FINAL)
    /// False once the monitor has said that it does not have this setting.
    Q_PROPERTY(bool supported READ supported NOTIFY changed FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY changed FINAL)

public:
    MonitorControl(Monitor& monitor, Setting setting);

    int value() const { return shown_; }
    bool supported() const { return supported_; }
    bool busy() const { return sending_ || wanted_.has_value(); }

    Q_INVOKABLE void set(int value);
    /// Like set(), but tries again a few times if the monitor does not answer.
    void setPersistently(int value);
    void refresh();
    /// Reads the value again if the last time was a while ago, to notice
    /// changes made on the monitor itself. Quiet and less often when the
    /// monitor does not answer.
    Q_INVOKABLE void poll();

signals:
    void changed();

private:
    void want(int value, int attempts);
    void send();
    void onSent(int value, const DeviceResult<void>& result);
    void onRead(const DeviceResult<int>& result);

    Monitor& monitor_;
    const Setting setting_;
    int shown_ = -1;
    int confirmed_ = -1;
    bool supported_ = true;
    bool sending_ = false;
    bool reading_ = false;
    std::optional<int> wanted_;
    int attemptsLeft_ = 0;
    int failedReads_ = 0;
    bool polling_ = false;
    std::chrono::seconds pollGap_;
    QDeadlineTimer nextPoll_;
    QTimer retrySend_;
    QTimer retryRead_;
};

class Monitor : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Get it from Monitors")
    Q_PROPERTY(QString id READ id CONSTANT FINAL)
    Q_PROPERTY(QString model READ model CONSTANT FINAL)
    Q_PROPERTY(bool builtIn READ builtIn CONSTANT FINAL)
    /// The user's own name for the monitor, or its model.
    Q_PROPERTY(QString name READ name NOTIFY nameChanged FINAL)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged FINAL)
    /// A sentence for the user, or empty when all is well.
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged FINAL)
    Q_PROPERTY(MonitorControl* brightness READ brightness CONSTANT FINAL)
    Q_PROPERTY(MonitorControl* contrast READ contrast CONSTANT FINAL)
    Q_PROPERTY(MonitorControl* volume READ volume CONSTANT FINAL)
    Q_PROPERTY(MonitorControl* input READ input CONSTANT FINAL)
    /// Seconds until tryInput() switches back. 0 when nothing is being tried.
    Q_PROPERTY(int trySecondsLeft READ trySecondsLeft NOTIFY tryChanged FINAL)

public:
    explicit Monitor(std::unique_ptr<Device> device, QObject* parent = nullptr);

    const QString& id() const { return info_.id; }
    const QString& model() const { return info_.model; }
    bool builtIn() const { return info_.builtIn; }
    QString name() const { return name_.isEmpty() ? info_.model : name_; }
    void setName(const QString& name);
    bool connected() const { return connected_; }
    QString problem() const { return problem_; }
    int trySecondsLeft() const { return trySecondsLeft_; }
    MonitorControl* brightness() { return &brightness_; }
    MonitorControl* contrast() { return &contrast_; }
    MonitorControl* volume() { return &volume_; }
    MonitorControl* input() { return &input_; }

    /// Reads all settings again.
    Q_INVOKABLE void refresh();
    /// Switches to an input and comes back after some seconds, unless
    /// keepInput() is called. Does nothing while the current input is unknown,
    /// because there would be no way back.
    Q_INVOKABLE void tryInput(int input, int seconds = 10);
    Q_INVOKABLE void keepInput();

    void setDisconnected();
    /// The monitor was found again.
    void reconnect(std::unique_ptr<Device> device);

signals:
    void nameChanged();
    void connectedChanged();
    void problemChanged();
    void tryChanged();
    /// The monitor went away while it was being used.
    void gone();

private:
    friend class MonitorControl;

    /// Runs job(device) on this monitor's thread, then done(result) here.
    template <class Job, class Done>
    void run(QObject* receiver, Job job, Done done) {
        worker_.post([device = device_, receiver, job = std::move(job), done = std::move(done)] {
            QMetaObject::invokeMethod(
                receiver, [result = job(**device), done] { done(result); }, Qt::QueuedConnection);
        });
    }
    void onSuccess();
    void onFailure(const DeviceError& error);
    void setProblem(const QString& problem);

    const DeviceInfo info_;
    QString name_;
    bool connected_ = true;
    QString problem_;
    int trySecondsLeft_ = 0;
    int inputBeforeTry_ = -1;
    QTimer tryTimer_;
    /// The inner pointer is only touched on the worker thread.
    std::shared_ptr<std::unique_ptr<Device>> device_;
    MonitorControl brightness_{*this, Setting::Brightness};
    MonitorControl contrast_{*this, Setting::Contrast};
    MonitorControl volume_{*this, Setting::Volume};
    MonitorControl input_{*this, Setting::Input};
    Worker worker_;  // last, so that it stops before the controls go away
};
