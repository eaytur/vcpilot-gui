pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Card {
    id: card

    required property Monitor monitor
    signal switcherRequested

    implicitHeight: column.implicitHeight + 2 * padding

    Timer {
        interval: 5000
        repeat: true
        running: Monitors.awake
        onTriggered: card.monitor.input.poll()
    }

    ColumnLayout {
        id: column
        width: parent.width
        spacing: 12

        RowLayout {
            spacing: 12

            Rectangle {
                implicitWidth: 40
                implicitHeight: 40
                radius: 10
                color: Theme.accentSoft

                Icon {
                    anchors.centerIn: parent
                    name: card.monitor.builtIn ? "laptop" : "monitor"
                    color: Theme.accent
                }
            }
            ColumnLayout {
                spacing: 0

                Text {
                    text: card.monitor.name
                    color: Theme.text
                    elide: Text.ElideRight
                    font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
                    Layout.fillWidth: true
                }
                Text {
                    text: card.monitor.model
                    visible: card.monitor.model !== card.monitor.name
                    color: Theme.textSoft
                    font.pixelSize: Theme.smallSize
                }
            }
            IconButton {
                iconName: "edit"
                label: qsTr("Rename")
                onClicked: renameDialog.open()
            }
            IconButton {
                iconName: "refresh"
                label: qsTr("Read the settings again")
                onClicked: card.monitor.refresh()
            }
        }

        Repeater {
            model: [
                { control: card.monitor.brightness, icon: "sun", text: qsTr("Brightness") },
                { control: card.monitor.contrast, icon: "contrast", text: qsTr("Contrast") },
                { control: card.monitor.volume, icon: "volume", text: qsTr("Volume") }
            ]

            SettingSlider {
                required property var modelData
                readonly property MonitorControl control: modelData.control

                visible: control.supported
                known: control.value >= 0
                value: Math.max(0, control.value)
                label: modelData.text
                iconName: modelData.icon
                accent: Theme.accent
                foreground: Theme.text
                track: Theme.window
                Layout.fillWidth: true
                onMoved: control.set(value)
            }
        }

        RowLayout {
            visible: card.monitor.input.supported && !card.monitor.builtIn
            spacing: 10

            Icon {
                name: "input"
                color: Theme.textSoft
                size: 18
                Layout.leftMargin: 12
            }
            Text {
                text: card.monitor.input.value < 0 ? qsTr("Reading the input…")
                      : qsTr("%1 (%2)").arg(Monitors.inputName(card.monitor.input.value)).arg(card.monitor.input.value)
                color: Theme.text
                font.pixelSize: Theme.bodySize
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Button {
                text: qsTr("Make a switcher")
                onClicked: card.switcherRequested()
            }
        }

        Hint {
            visible: card.monitor.problem !== ""
            text: card.monitor.problem
            Layout.fillWidth: true
        }
    }

    Dialog {
        id: renameDialog
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Rename monitor")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAboutToShow: {
            nameField.text = card.monitor.name;
            nameField.selectAll();
            nameField.forceActiveFocus();
        }
        onAccepted: Monitors.rename(card.monitor.id, nameField.text === card.monitor.model ? "" : nameField.text)

        TextField {
            id: nameField
            width: 300
            placeholderText: card.monitor.model
            onAccepted: renameDialog.accept()
        }
    }
}
