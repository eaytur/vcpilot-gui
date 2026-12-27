pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollPage {
    id: page

    signal createRequested(draft: var)

    title: qsTr("Monitors")
    subtitle: qsTr("Adjust your monitors here, or make a widget to do it from the desktop.")
    actions: [
        BusyIndicator {
            running: Monitors.scanning
            implicitWidth: 28
            implicitHeight: 28
        },
        IconButton {
            iconName: "refresh"
            label: qsTr("Look for monitors again")
            enabled: !Monitors.scanning
            onClicked: Monitors.rescan()
        }
    ]

    Hint {
        visible: Monitors.problem !== ""
        text: Monitors.problem
        Layout.fillWidth: true
    }
    Hint {
        visible: Monitors.list.length === 0 && !Monitors.scanning && Monitors.problem === ""
        text: qsTr("No monitors found. Check that DDC/CI is turned on in the monitor's own menu.")
        Layout.fillWidth: true
    }

    GridLayout {
        columns: Math.max(1, Math.floor(page.availableWidth / 380))
        columnSpacing: 16
        rowSpacing: 16
        uniformCellWidths: true
        Layout.fillWidth: true

        Repeater {
            model: Monitors.list

            MonitorCard {
                required property Monitor modelData

                monitor: modelData
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                onSwitcherRequested: page.createRequested(Widgets.draft("inputs", modelData.id, modelData.input.value))
            }
        }
    }
}
