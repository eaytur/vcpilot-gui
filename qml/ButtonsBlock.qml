import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// The "inputs" and "presets" blocks of a widget: a grid of named buttons.
Item {
    id: block

    required property var config
    required property var monitors
    required property WidgetView view

    readonly property int columns: Math.max(1, Math.min(3, config.items.length))

    function isActive(item): bool {
        if (monitors.length === 0)
            return false;
        if (config.type === "inputs")
            return monitors.every(m => !m.input.supported || m.input.value === item.value);
        return false;
    }

    function trigger(item) {
        for (const monitor of monitors) {
            if (config.type === "inputs") {
                monitor.input.set(item.value);
                continue;
            }
            for (const setting of ["brightness", "contrast", "volume"]) {
                if (item[setting] !== undefined)
                    monitor[setting].set(item[setting]);
            }
        }
    }

    implicitHeight: grid.implicitHeight

    GridLayout {
        id: grid
        width: parent.width
        columns: block.columns
        columnSpacing: 8 * block.view.unit
        rowSpacing: 8 * block.view.unit
        uniformCellWidths: true

        Repeater {
            model: block.config.items

            AbstractButton {
                id: button

                required property var modelData
                readonly property bool active: block.isActive(modelData)
                readonly property color ink: active ? block.view.accentText : block.view.foreground

                Layout.fillWidth: true
                implicitHeight: 64 * block.view.unit
                enabled: block.monitors.length > 0
                text: modelData.name
                scale: pressed ? 0.96 : 1
                onClicked: block.trigger(modelData)

                Behavior on scale { NumberAnimation { duration: 90 } }

                background: Rectangle {
                    radius: 10 * block.view.unit
                    color: button.active ? block.view.accent
                         : button.hovered ? block.view.hover : block.view.raised
                    border.width: button.visualFocus ? 2 : 0
                    border.color: block.view.foreground
                }
                contentItem: ColumnLayout {
                    spacing: 5 * block.view.unit

                    Icon {
                        name: button.modelData.icon
                        color: button.ink
                        size: 21 * block.view.unit
                        Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
                    }
                    Text {
                        text: button.text
                        color: button.ink
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                        font { pixelSize: 12.5 * block.view.unit; weight: button.active ? Font.DemiBold : Font.Normal }
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        Layout.leftMargin: 4
                        Layout.rightMargin: 4
                    }
                }
            }
        }
    }
}
