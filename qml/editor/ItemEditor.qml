pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One button of a widget: its icon, name, and what it does.
Rectangle {
    id: itemEditor

    required property var item
    required property bool isInput
    required property Monitor monitor

    signal edited
    signal removed

    implicitHeight: column.implicitHeight + 20
    radius: 8
    color: Theme.window

    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
        spacing: 8

        RowLayout {
            spacing: 8

            IconPicker {
                iconName: itemEditor.item.icon
                onChosen: name => {
                    itemEditor.item.icon = name;
                    itemEditor.edited();
                }
            }
            TextField {
                text: itemEditor.item.name
                placeholderText: qsTr("Name, for example PS5")
                Accessible.name: qsTr("Button name")
                Layout.fillWidth: true
                onTextEdited: {
                    itemEditor.item.name = text;
                    itemEditor.edited();
                }
            }
            IconButton {
                iconName: "close"
                label: qsTr("Remove button")
                onClicked: itemEditor.removed()
            }
        }

        Loader {
            Layout.fillWidth: true
            sourceComponent: itemEditor.isInput ? inputEditor : presetEditor
        }
        Component {
            id: inputEditor
            InputEditor {
                value: itemEditor.item.value
                monitor: itemEditor.monitor
                onChosen: value => {
                    itemEditor.item.value = value;
                    itemEditor.edited();
                }
            }
        }
        Component {
            id: presetEditor
            PresetEditor {
                item: itemEditor.item
                onEdited: itemEditor.edited()
            }
        }
    }
}
