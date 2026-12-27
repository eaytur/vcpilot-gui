#include "widgets/widget_config.hpp"

#include <QJsonArray>
#include <QTest>

class WidgetConfigTest : public QObject {
    Q_OBJECT

private slots:
    void fillsInWhatIsMissing() {
        const auto widget = normalizeWidget({});
        QVERIFY(!widget["id"].toString().isEmpty());
        QVERIFY(!widget["name"].toString().isEmpty());
        QCOMPARE(widget["visible"].toBool(), true);
        QCOMPARE(widget["look"].toObject()["size"].toString(), "medium");
        QVERIFY(!widget.contains("place"));
    }

    void changesNothingTheSecondTime() {
        for (const QString name : {"inputs", "sliders", "presets", "empty"}) {
            const auto widget = widgetFromTemplate(name, "MONITOR", 0x0F);
            QCOMPARE(normalizeWidget(widget), widget);
        }
    }

    void dropsNonsense() {
        const auto widget = normalizeWidget(
            {{"look", QJsonObject{{"opacity", 5}, {"color", "no color"}, {"theme", "pink"}}},
             {"blocks",
              QJsonArray{QJsonObject{{"type", "standby"}},
                         QJsonObject{{"type", "slider"}, {"setting", "power"}},
                         QJsonObject{
                             {"type", "inputs"},
                             {"items", QJsonArray{QJsonObject{{"name", "TV"}, {"value", 700}},
                                                  QJsonObject{{"name", "PC"}, {"value", 15}}}}}}}});
        QCOMPARE(widget["look"].toObject()["opacity"].toInt(), 40);
        QCOMPARE(widget["look"].toObject()["theme"].toString(), "auto");
        const auto blocks = widget["blocks"].toArray();
        QCOMPARE(blocks.size(), 2);
        QCOMPARE(blocks[0].toObject()["setting"].toString(), "brightness");
        const auto items = blocks[1].toObject()["items"].toArray();
        QCOMPARE(items.size(), 1);
        QCOMPARE(items[0].toObject()["name"].toString(), "PC");
    }

    void theSwitcherStartsWithTheCurrentInput() {
        const auto first = [](int current) {
            const auto block =
                widgetFromTemplate("inputs", "M", current)["blocks"].toArray()[0].toObject();
            const auto items = block["items"].toArray();
            return std::pair(items[0].toObject()["value"].toInt(),
                             items[1].toObject()["value"].toInt());
        };
        QCOMPARE(first(0x10), std::pair(0x10, 0x11));
        QCOMPARE(first(0x11), std::pair(0x11, 0x0F));
        QCOMPARE(first(-1), std::pair(0x0F, 0x11));
    }
};

QTEST_GUILESS_MAIN(WidgetConfigTest)
#include "widget_config_test.moc"
