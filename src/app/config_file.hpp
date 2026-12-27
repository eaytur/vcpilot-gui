#pragma once

#include <QJsonObject>
#include <QString>

/// The JSON file with widgets and settings. Every change is written at once,
/// so nothing is lost when Windows shuts down.
class ConfigFile {
public:
    explicit ConfigFile(QString path);

    QJsonValue value(const QString& key) const { return root_.value(key); }
    /// False when the file could not be written.
    bool setValue(const QString& key, const QJsonValue& value);

private:
    QString path_;
    QJsonObject root_;
};
