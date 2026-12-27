pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// The "inputs" and "presets" blocks of a widget: a grid of named buttons.
Item {
    id: block

    required property var config
    required property var monitors
    required property WidgetTheme theme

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

    // Notices when the input changes without this app, for example because a
    // console was turned off.
    Timer {
        interval: 5000
        repeat: true
        running: Monitors.awake && block.config.type === "inputs"
        onTriggered: block.monitors.forEach(monitor => monitor.input.poll())
    }

    GridLayout {
        id: grid
        width: parent.width
        columns: block.columns
        columnSpacing: 8 * block.theme.unit
        rowSpacing: 8 * block.theme.unit
        uniformCellWidths: true

        Repeater {
            model: block.config.items

            AbstractButton {
                id: button

                required property var modelData
                readonly property bool active: block.isActive(modelData)
                readonly property color ink: active ? block.theme.accentText : block.theme.foreground

                Layout.fillWidth: true
                implicitHeight: 64 * block.theme.unit
                enabled: block.monitors.length > 0
                text: modelData.name
                scale: pressed ? 0.96 : 1
                onClicked: block.trigger(modelData)

                Behavior on scale { NumberAnimation { duration: 90 } }

                background: Rectangle {
                    radius: 10 * block.theme.unit
                    color: button.active ? block.theme.accent
                         : button.hovered ? block.theme.hover : block.theme.raised
                    border.width: button.visualFocus ? 2 : 0
                    border.color: block.theme.foreground
                }
                contentItem: ColumnLayout {
                    spacing: 5 * block.theme.unit

                    Icon {
                        name: button.modelData.icon
                        color: button.ink
                        size: 21 * block.theme.unit
                        Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
                    }
                    Text {
                        text: button.text
                        color: button.ink
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                        font { pixelSize: 12.5 * block.theme.unit; weight: button.active ? Font.DemiBold : Font.Normal }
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
