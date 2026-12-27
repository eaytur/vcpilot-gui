#include "config_file.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

ConfigFile::ConfigFile(QString path) : path_(std::move(path)) {
    QFile file(path_);
    if (!file.open(QIODevice::ReadOnly)) return;
    const auto document = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (document.isObject()) {
        root_ = document.object();
    } else {
        // Keep the damaged file, so that it can still be repaired by hand.
        QFile::remove(path_ + ".broken");
        QFile::rename(path_, path_ + ".broken");
    }
}

bool ConfigFile::setValue(const QString& key, const QJsonValue& value) {
    if (root_.value(key) == value) return true;
    root_[key] = value;
    QDir().mkpath(QFileInfo(path_).path());
    QSaveFile file(path_);  // replaces the old file only once all is written
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(QJsonDocument(root_).toJson());
    return file.commit();
}
