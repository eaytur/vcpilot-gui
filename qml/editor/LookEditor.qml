pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Card {
    id: lookEditor

    required property var look
    signal changed(key: string, value: var)

    implicitHeight: grid.implicitHeight + 2 * padding

    GridLayout {
        id: grid
        width: parent.width
        columns: 2
        columnSpacing: 24
        rowSpacing: 14

        Label { text: qsTr("Colour") }
        Row {
            spacing: 8

            Repeater {
                model: ["#3b82f6", "#8b5cf6", "#ec4899", "#ef4444", "#f97316", "#eab308", "#22c55e", "#14b8a6", "#64748b"]

                AbstractButton {
                    id: swatch

                    required property string modelData

                    implicitWidth: 28
                    implicitHeight: 28
                    checked: lookEditor.look.color === modelData
                    Accessible.name: qsTr("Colour %1").arg(modelData)
                    onClicked: lookEditor.changed("color", modelData)

                    Rectangle {
                        anchors.fill: parent
                        radius: 14
                        color: "transparent"
                        border { width: swatch.checked || swatch.visualFocus ? 2 : 0; color: Theme.text }

                        Rectangle {
                            anchors { fill: parent; margins: 4 }
                            radius: 10
                            color: swatch.modelData
                        }
                    }
                }
            }
        }

        Label { text: qsTr("Size") }
        ChoiceBox {
            choices: [{ value: "small", text: qsTr("Small") }, { value: "medium", text: qsTr("Medium") }, { value: "large", text: qsTr("Large") }]
            value: lookEditor.look.size
            onChosen: value => lookEditor.changed("size", value)
        }

        Label { text: qsTr("Theme") }
        ChoiceBox {
            choices: [{ value: "auto", text: qsTr("Same as the app") }, { value: "light", text: qsTr("Light") }, { value: "dark", text: qsTr("Dark") }]
            value: lookEditor.look.theme
            onChosen: value => lookEditor.changed("theme", value)
        }

        Label { text: qsTr("Background") }
        RowLayout {
            Slider {
                from: 40
                to: 100
                value: lookEditor.look.opacity
                Accessible.name: qsTr("Background")
                Layout.fillWidth: true
                onMoved: lookEditor.changed("opacity", Math.round(value))
            }
            Label {
                text: lookEditor.look.opacity + "%"
                Layout.preferredWidth: 40
            }
        }

        Label { text: qsTr("Title") }
        Switch {
            checked: lookEditor.look.showTitle
            Accessible.name: qsTr("Show the title")
            onToggled: lookEditor.changed("showTitle", checked)
        }
    }
}
