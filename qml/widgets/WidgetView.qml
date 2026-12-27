pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// What a widget looks like. Used on the desktop and as a preview.
Rectangle {
    id: root

    required property var config

    /// Texts below the content, for example when a monitor is not connected.
    readonly property list<string> notes: {
        const notes = [];
        for (const block of config.blocks) {
            const monitors = Monitors.list.length >= 0 ? Monitors.resolve(block.monitor) : [];
            if (monitors.length === 0 && !Monitors.scanning)
                notes.push(block.monitor ? qsTr("%1 is not connected").arg(Monitors.nameOf(block.monitor)) : qsTr("No monitor chosen"));
            for (const monitor of monitors) {
                if (monitor.problem)
                    notes.push(monitor.name + ": " + monitor.problem);
            }
        }
        return [...new Set(notes)];
    }

    implicitWidth: 256 * widgetTheme.unit
    implicitHeight: content.implicitHeight + 28 * widgetTheme.unit
    radius: 16 * widgetTheme.unit
    color: Qt.alpha(widgetTheme.dark ? "#202126" : "#fbfbfd", config.look.opacity / 100)
    border.color: widgetTheme.dark ? "#2effffff" : "#1f000000"

    WidgetTheme {
        id: widgetTheme
        look: root.config.look
    }

    ColumnLayout {
        id: content
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 * widgetTheme.unit }
        spacing: 10 * widgetTheme.unit

        Text {
            visible: root.config.look.showTitle
            text: root.config.name
            color: widgetTheme.foreground
            elide: Text.ElideRight
            font { pixelSize: 14 * widgetTheme.unit; weight: Font.DemiBold }
            Layout.fillWidth: true
        }

        Repeater {
            model: root.config.blocks

            Loader {
                id: loader

                required property var modelData
                readonly property var monitors: Monitors.list.length >= 0 ? Monitors.resolve(modelData.monitor) : []

                Layout.fillWidth: true
                sourceComponent: modelData.type === "slider" ? sliderBlock : buttonsBlock

                Component {
                    id: sliderBlock
                    SliderBlock { config: loader.modelData; monitors: loader.monitors; theme: widgetTheme }
                }
                Component {
                    id: buttonsBlock
                    ButtonsBlock { config: loader.modelData; monitors: loader.monitors; theme: widgetTheme }
                }
            }
        }

        Text {
            visible: root.config.blocks.length === 0
            text: qsTr("This widget is empty.")
            color: widgetTheme.soft
            font.pixelSize: 13 * widgetTheme.unit
        }

        Repeater {
            model: root.notes

            Text {
                required property string modelData
                text: modelData
                color: widgetTheme.soft
                wrapMode: Text.WordWrap
                font.pixelSize: 11.5 * widgetTheme.unit
                Layout.fillWidth: true
            }
        }
    }
}
