#include "app/config_file.hpp"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class ConfigFileTest : public QObject {
    Q_OBJECT

    QTemporaryDir folder_;

private slots:
    void remembersValues() {
        const auto path = folder_.filePath("new/settings.json");
        QVERIFY(ConfigFile(path).setValue("theme", "dark"));
        QCOMPARE(ConfigFile(path).value("theme").toString(), "dark");
    }

    void keepsADamagedFile() {
        const auto path = folder_.filePath("damaged.json");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ \"widgets\": [");
        file.close();

        ConfigFile config(path);
        QVERIFY(config.value("widgets").isUndefined());
        QVERIFY(QFile::exists(path + ".broken"));
        QVERIFY(config.setValue("theme", "light"));
    }
};

QTEST_GUILESS_MAIN(ConfigFileTest)
#include "config_file_test.moc"
