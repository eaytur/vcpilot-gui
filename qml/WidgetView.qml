import QtQuick
import QtQuick.Layouts

// What a widget looks like. Used on the desktop and as a preview.
Rectangle {
    id: root

    required property var config

    readonly property var look: config.look
    readonly property real unit: ({ small: 0.85, medium: 1, large: 1.25 })[look.size]
    readonly property bool dark: look.theme === "auto" ? Theme.dark : look.theme === "dark"
    readonly property color accent: look.color
    readonly property color foreground: dark ? "#f5f6f8" : "#16181d"
    readonly property color soft: dark ? "#b4b8c2" : "#555c69"
    readonly property color raised: dark ? "#1cffffff" : "#12000000"
    readonly property color hover: dark ? "#30ffffff" : "#20000000"
    /// Readable on the accent colour.
    readonly property color accentText: 0.299 * accent.r + 0.587 * accent.g + 0.114 * accent.b > 0.6 ? "#16181d" : "#ffffff"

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

    implicitWidth: 256 * unit
    implicitHeight: content.implicitHeight + 28 * unit
    radius: 16 * unit
    color: Qt.alpha(dark ? "#202126" : "#fbfbfd", look.opacity / 100)
    border.color: dark ? "#2effffff" : "#1f000000"

    ColumnLayout {
        id: content
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 * root.unit }
        spacing: 10 * root.unit

        Text {
            visible: root.look.showTitle
            text: root.config.name
            color: root.foreground
            elide: Text.ElideRight
            font { pixelSize: 14 * root.unit; weight: Font.DemiBold }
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
                    SliderBlock { config: loader.modelData; monitors: loader.monitors; view: root }
                }
                Component {
                    id: buttonsBlock
                    ButtonsBlock { config: loader.modelData; monitors: loader.monitors; view: root }
                }
            }
        }

        Text {
            visible: root.config.blocks.length === 0
            text: qsTr("This widget is empty.")
            color: root.soft
            font.pixelSize: 13 * root.unit
        }

        Repeater {
            model: root.notes

            Text {
                required property string modelData
                text: modelData
                color: root.soft
                wrapMode: Text.WordWrap
                font.pixelSize: 11.5 * root.unit
                Layout.fillWidth: true
            }
        }
    }
}
