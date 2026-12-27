#pragma once

#include "display_power.hpp"
#include "monitor.hpp"

#include <QObject>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantList>

#include <memory>

class ConfigFile;

/// All monitors, known in QML as "Monitors".
class MonitorService : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Monitors)
    QML_SINGLETON
    /// The connected monitors.
    Q_PROPERTY(QList<QObject*> list READ list NOTIFY listChanged FINAL)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged FINAL)
    Q_PROPERTY(QString problem READ problem NOTIFY scanningChanged FINAL)
    /// False while Windows has turned the screens off. Some monitors hang when
    /// they get commands then.
    Q_PROPERTY(bool awake READ awake NOTIFY awakeChanged FINAL)
    /// The usual inputs as {name, value}, for pickers.
    Q_PROPERTY(QVariantList commonInputs READ commonInputs CONSTANT FINAL)

public:
    MonitorService(std::unique_ptr<Backend> backend, ConfigFile& config);
    static MonitorService* create(QQmlEngine*, QJSEngine*);

    QList<QObject*> list() const;
    bool scanning() const { return scanning_; }
    QString problem() const { return problem_; }
    bool awake() const { return power_.isOn(); }
    QVariantList commonInputs() const;

    /// Looks for monitors that were plugged in or removed.
    Q_INVOKABLE void rescan();
    /// The monitors a widget controls: one ID, or "all".
    Q_INVOKABLE QList<QObject*> resolve(const QString& target) const;
    /// Also knows monitors that are not connected now.
    Q_INVOKABLE QString nameOf(const QString& target) const;
    Q_INVOKABLE void rename(const QString& id, const QString& name);
    Q_INVOKABLE QString inputName(int input) const;

signals:
    void listChanged();
    void scanningChanged();
    void awakeChanged();

private:
    void onScanned(DeviceResult<DeviceList>& result);

    ConfigFile& config_;
    std::shared_ptr<Backend> backend_;
    std::vector<std::unique_ptr<Monitor>> monitors_;  ///< Also those that went away.
    bool scanning_ = false;
    bool scanAgain_ = false;
    int failedScans_ = 0;
    QString problem_;
    QTimer rescanSoon_;
    DisplayPower power_;
    Worker worker_;
};
