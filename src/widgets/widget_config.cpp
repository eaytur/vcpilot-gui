#include "widget_config.hpp"

#include <QColor>
#include <QCoreApplication>
#include <QJsonArray>
#include <QStringList>
#include <QUuid>

#include <algorithm>

namespace {

const QStringList settings{"brightness", "contrast", "volume"};

QString tr(const char* text) { return QCoreApplication::translate("WidgetConfig", text); }

QString oneOf(const QJsonValue& value, const QStringList& allowed) {
    const auto text = value.toString();
    return allowed.contains(text) ? text : allowed.first();
}

QJsonObject normalizeLook(const QJsonObject& look) {
    const QColor color(look["color"].toString());
    return {{"color", color.isValid() ? color.name() : "#3b82f6"},
            {"theme", oneOf(look["theme"], {"auto", "light", "dark"})},
            {"size", oneOf(look["size"], {"medium", "small", "large"})},
            {"opacity", std::clamp(look["opacity"].toInt(94), 40, 100)},
            {"showTitle", look["showTitle"].toBool(true)}};
}

QJsonObject normalizeItem(const QJsonObject& item, bool isInput) {
    QJsonObject result{{"name", item["name"].toString().trimmed()},
                       {"icon", item["icon"].toString(isInput ? "monitor" : "sun")}};
    if (isInput) {
        const int value = item["value"].toInt();
        if (value < 1 || value > 0xFF) return {};
        result["value"] = value;
    } else {
        for (const auto& setting : settings) {
            if (item[setting].isDouble())
                result[setting] = std::clamp(item[setting].toInt(), 0, 100);
        }
    }
    return result;
}

QJsonObject normalizeBlock(const QJsonObject& block) {
    const auto type = block["type"].toString();
    QJsonObject result{{"type", type}, {"monitor", block["monitor"].toString()}};
    if (type == "slider") {
        result["setting"] = oneOf(block["setting"], settings);
    } else if (type == "inputs" || type == "presets") {
        QJsonArray items;
        for (const auto& item : block["items"].toArray()) {
            const auto valid = normalizeItem(item.toObject(), type == "inputs");
            if (!valid.isEmpty()) items.append(valid);
        }
        result["items"] = items;
    } else {
        return {};
    }
    return result;
}

QJsonObject slider(const QString& setting, const QString& monitor) {
    return {{"type", "slider"}, {"setting", setting}, {"monitor", monitor}};
}

QJsonObject preset(const QString& name, const QString& icon, int brightness) {
    return {{"name", name}, {"icon", icon}, {"brightness", brightness}};
}

}  // namespace

QJsonObject normalizeWidget(const QJsonObject& widget) {
    auto id = widget["id"].toString();
    if (id.isEmpty()) id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto name = widget["name"].toString().trimmed();
    if (name.isEmpty()) name = tr("Widget");

    QJsonArray blocks;
    for (const auto& block : widget["blocks"].toArray()) {
        const auto valid = normalizeBlock(block.toObject());
        if (!valid.isEmpty()) blocks.append(valid);
    }
    QJsonObject result{{"id", id},
                       {"name", name},
                       {"visible", widget["visible"].toBool(true)},
                       {"locked", widget["locked"].toBool(false)},
                       {"onTop", widget["onTop"].toBool(false)},
                       {"look", normalizeLook(widget["look"].toObject())},
                       {"blocks", blocks}};
    if (widget["place"].isObject()) result["place"] = widget["place"];
    return result;
}

QJsonObject widgetFromTemplate(const QString& name, const QString& monitor, int currentInput) {
    QString title = tr("My widget");
    QJsonArray blocks;
    if (name == "inputs") {
        title = tr("Input");
        constexpr int displayPort1 = 0x0F;
        constexpr int hdmi1 = 0x11;
        const int pc = currentInput > 0 ? currentInput : displayPort1;
        const int console = pc == hdmi1 ? displayPort1 : hdmi1;
        blocks.append(QJsonObject{
            {"type", "inputs"},
            {"monitor", monitor},
            {"items",
             QJsonArray{QJsonObject{{"name", "PC"}, {"icon", "desktop"}, {"value", pc}},
                        QJsonObject{{"name", "PS5"}, {"icon", "gamepad"}, {"value", console}}}}});
    } else if (name == "sliders") {
        title = tr("Monitor");
        blocks = {slider("brightness", monitor), slider("contrast", monitor),
                  slider("volume", monitor)};
    } else if (name == "presets") {
        title = tr("Brightness");
        blocks = {slider("brightness", "all"),
                  QJsonObject{{"type", "presets"},
                              {"monitor", "all"},
                              {"items", QJsonArray{preset(tr("Day"), "sun", 80),
                                                   preset(tr("Evening"), "sunset", 45),
                                                   preset(tr("Night"), "moon", 15)}}}};
    }
    return normalizeWidget({{"name", title}, {"blocks", blocks}});
}
