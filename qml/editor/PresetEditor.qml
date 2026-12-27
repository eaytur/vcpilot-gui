pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// What a preset button sets. Settings that are not ticked stay as they are.
ColumnLayout {
    id: presetEditor

    required property var item
    signal edited

    spacing: 0

    Repeater {
        model: [
            { key: "brightness", text: qsTr("Brightness") },
            { key: "contrast", text: qsTr("Contrast") },
            { key: "volume", text: qsTr("Volume") }
        ]

        RowLayout {
            id: row

            required property var modelData

            function store() {
                if (box.checked)
                    presetEditor.item[modelData.key] = Math.round(slider.value);
                else
                    delete presetEditor.item[modelData.key];
                presetEditor.edited();
            }

            spacing: 10

            CheckBox {
                id: box
                text: row.modelData.text
                checked: presetEditor.item[row.modelData.key] !== undefined
                Layout.preferredWidth: 130
                onToggled: row.store()
            }
            Slider {
                id: slider
                from: 0
                to: 100
                enabled: box.checked
                value: presetEditor.item[row.modelData.key] ?? 50
                Accessible.name: row.modelData.text
                Layout.fillWidth: true
                onMoved: row.store()
            }
            Label {
                text: box.checked ? Math.round(slider.value) + "%" : "–"
                Layout.preferredWidth: 40
            }
        }
    }
}
