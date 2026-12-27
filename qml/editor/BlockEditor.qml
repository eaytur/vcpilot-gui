pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One block of a widget: a slider, input buttons or preset buttons. Changes
// the block in place and then tells the editor.
Card {
    id: blockEditor

    required property var block
    required property bool first
    required property bool last
    property var items: block.items ?? []

    signal edited
    signal moved(by: int)
    signal removed

    readonly property var titles: ({
        inputs: qsTr("Input buttons"), presets: qsTr("Preset buttons"),
        brightness: qsTr("Brightness slider"), contrast: qsTr("Contrast slider"), volume: qsTr("Volume slider")
    })
    /// Only for input buttons, which belong to one monitor.
    property Monitor monitor: null

    function findMonitor() {
        monitor = block.type === "inputs" ? (Monitors.resolve(block.monitor)[0] ?? null) : null;
    }
    function rebuildItems() {
        items = [...block.items];
        edited();
    }

    implicitHeight: column.implicitHeight + 2 * padding
    padding: 16
    Component.onCompleted: findMonitor()

    Connections {
        target: Monitors
        function onListChanged() { blockEditor.findMonitor(); }
    }

    ColumnLayout {
        id: column
        width: parent.width
        spacing: 12

        RowLayout {
            spacing: 4

            Label {
                text: blockEditor.titles[blockEditor.block.type === "slider" ? blockEditor.block.setting : blockEditor.block.type]
                font { pixelSize: Theme.bodySize; weight: Font.DemiBold }
                Layout.fillWidth: true
            }
            MonitorPicker {
                monitor: blockEditor.block.monitor
                allowAll: blockEditor.block.type !== "inputs"
                onChosen: id => {
                    blockEditor.block.monitor = id;
                    blockEditor.findMonitor();
                    blockEditor.edited();
                }
            }
            IconButton {
                iconName: "up"
                label: qsTr("Move up")
                enabled: !blockEditor.first
                onClicked: blockEditor.moved(-1)
            }
            IconButton {
                iconName: "down"
                label: qsTr("Move down")
                enabled: !blockEditor.last
                onClicked: blockEditor.moved(1)
            }
            IconButton {
                iconName: "trash"
                label: qsTr("Remove")
                onClicked: blockEditor.removed()
            }
        }

        Loader {
            active: blockEditor.monitor !== null
            visible: active
            Layout.fillWidth: true
            sourceComponent: InputStatus { monitor: blockEditor.monitor }
        }

        Repeater {
            model: blockEditor.items

            ItemEditor {
                required property int index

                item: blockEditor.block.items[index]
                isInput: blockEditor.block.type === "inputs"
                monitor: blockEditor.monitor
                Layout.fillWidth: true
                onEdited: blockEditor.edited()
                onRemoved: {
                    blockEditor.block.items.splice(index, 1);
                    blockEditor.rebuildItems();
                }
            }
        }

        Button {
            visible: blockEditor.block.type !== "slider"
            text: qsTr("Add button")
            onClicked: {
                const used = blockEditor.block.items.map(item => item.value);
                const free = Monitors.commonInputs.find(input => !used.includes(input.value));
                blockEditor.block.items.push(blockEditor.block.type === "inputs"
                    ? { name: free?.name ?? qsTr("Input"), icon: "monitor", value: free?.value ?? 17 }
                    : { name: qsTr("Preset"), icon: "sun", brightness: 50 });
                blockEditor.rebuildItems();
            }
        }
    }
}
