pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.FluentWinUI3
import QtQuick.Layouts

Rectangle {
    id: sidebar

    required property string page
    signal selected(page: string)

    implicitWidth: 210
    color: Theme.card

    Rectangle {
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
        width: 1
        color: Theme.border
    }

    ColumnLayout {
        anchors { fill: parent; margins: 12 }
        spacing: 4

        RowLayout {
            spacing: 10
            Layout.margins: 8
            Layout.bottomMargin: 16

            Image {
                source: "qrc:/assets/vcpilot.png"
                sourceSize { width: 56; height: 56 }
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
            }
            Text {
                text: "vcpilot"
                color: Theme.text
                font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
            }
        }

        Repeater {
            model: [
                { page: "widgets", icon: "widgets", text: qsTr("Widgets") },
                { page: "monitors", icon: "monitor", text: qsTr("Monitors") },
                { page: "settings", icon: "settings", text: qsTr("Settings") }
            ]

            AbstractButton {
                id: entry

                required property var modelData
                readonly property bool current: modelData.page === sidebar.page
                readonly property color ink: current ? Theme.accent : Theme.text

                text: modelData.text
                Layout.fillWidth: true
                implicitHeight: 42
                onClicked: sidebar.selected(modelData.page)

                background: Rectangle {
                    radius: 8
                    color: entry.current ? Theme.accentSoft : entry.hovered ? Theme.window : "transparent"
                    border { width: entry.visualFocus ? 2 : 0; color: Theme.accent }
                }
                contentItem: RowLayout {
                    spacing: 12

                    Icon {
                        name: entry.modelData.icon
                        color: entry.ink
                        Layout.leftMargin: 12
                    }
                    Text {
                        text: entry.text
                        color: entry.ink
                        font { pixelSize: Theme.bodySize; weight: entry.current ? Font.DemiBold : Font.Normal }
                        Layout.fillWidth: true
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
