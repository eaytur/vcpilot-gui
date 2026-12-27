pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Edits a copy of a widget. Nothing changes on the desktop until it is saved.
Item {
    id: editor

    /// The widget to start with.
    required property var draft
    /// The edited copy. It is changed in place while typing, so that text
    /// fields keep their focus. Call touch() afterwards, or rebuild() when
    /// blocks were added, moved or removed.
    readonly property var work: JSON.parse(JSON.stringify(draft))
    property var preview: draft
    property var blocks: draft.blocks

    signal done
    signal canceled

    function touch() {
        preview = JSON.parse(JSON.stringify(work));
    }
    function rebuild() {
        blocks = [...work.blocks];
        touch();
    }
    function setLook(key: string, value: var) {
        work.look[key] = value;
        touch();
    }
    function addBlock(type: string, setting: string) {
        const monitor = Monitors.list.find(m => !m.builtIn) ?? Monitors.list[0];
        const block = { type: type, monitor: monitor?.id ?? "" };
        if (type === "slider")
            block.setting = setting;
        else
            block.items = [];
        work.blocks.push(block);
        rebuild();
    }

    Keys.onEscapePressed: canceled()

    RowLayout {
        anchors.fill: parent
        spacing: 0

        ScrollPage {
            id: form
            title: qsTr("Edit widget")
            Layout.fillWidth: true
            Layout.fillHeight: true

            SettingRow {
                title: qsTr("Name")
                Layout.fillWidth: true

                TextField {
                    text: editor.work.name
                    Accessible.name: qsTr("Name")
                    Layout.preferredWidth: 220
                    onTextEdited: {
                        editor.work.name = text;
                        editor.touch();
                    }
                }
            }

            Text {
                text: qsTr("Content")
                color: Theme.text
                font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
            }
            Repeater {
                model: editor.blocks

                BlockEditor {
                    required property int index

                    // Not modelData, which is a copy.
                    block: editor.work.blocks[index]
                    first: index === 0
                    last: index === editor.blocks.length - 1
                    Layout.fillWidth: true
                    onEdited: editor.touch()
                    onMoved: by => {
                        const blocks = editor.work.blocks;
                        blocks.splice(index + by, 0, blocks.splice(index, 1)[0]);
                        editor.rebuild();
                    }
                    onRemoved: {
                        editor.work.blocks.splice(index, 1);
                        editor.rebuild();
                    }
                }
            }
            Button {
                text: qsTr("Add content")
                onClicked: addMenu.open()

                Menu {
                    id: addMenu
                    y: parent.height

                    MenuItem { text: qsTr("Input buttons"); onTriggered: editor.addBlock("inputs", "") }
                    MenuItem { text: qsTr("Preset buttons"); onTriggered: editor.addBlock("presets", "") }
                    MenuItem { text: qsTr("Brightness slider"); onTriggered: editor.addBlock("slider", "brightness") }
                    MenuItem { text: qsTr("Contrast slider"); onTriggered: editor.addBlock("slider", "contrast") }
                    MenuItem { text: qsTr("Volume slider"); onTriggered: editor.addBlock("slider", "volume") }
                }
            }

            Text {
                text: qsTr("Look")
                color: Theme.text
                font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
                Layout.topMargin: 8
            }
            LookEditor {
                look: editor.preview.look
                Layout.fillWidth: true
                onChanged: (key, value) => editor.setLook(key, value)
            }
        }

        Rectangle {
            color: Theme.card
            Layout.preferredWidth: 380
            Layout.fillHeight: true

            Rectangle {
                width: 1
                height: parent.height
                color: Theme.border
            }

            ColumnLayout {
                anchors { fill: parent; margins: 24 }
                spacing: 16

                Text {
                    text: qsTr("Preview")
                    color: Theme.text
                    font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
                }
                Rectangle {
                    // Stands for the wallpaper, so that transparency shows.
                    radius: 12
                    clip: true
                    gradient: Gradient {
                        GradientStop { position: 0; color: Theme.dark ? "#23406e" : "#8fb8f2" }
                        GradientStop { position: 1; color: Theme.dark ? "#4a2d5c" : "#d9b8ea" }
                    }
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    WidgetView {
                        anchors.centerIn: parent
                        width: implicitWidth
                        height: implicitHeight
                        enabled: false  // looking must not switch anything
                        config: editor.preview
                    }
                }
                RowLayout {
                    spacing: 8
                    Layout.alignment: Qt.AlignRight

                    Button {
                        text: qsTr("Cancel")
                        onClicked: editor.canceled()
                    }
                    Button {
                        text: qsTr("Save")
                        highlighted: true
                        onClicked: {
                            Widgets.save(editor.work);
                            editor.done();
                        }
                    }
                }
            }
        }
    }
}
