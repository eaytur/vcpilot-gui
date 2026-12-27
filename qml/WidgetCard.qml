import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Card {
    id: card

    required property var config
    signal editRequested

    readonly property string summary: {
        const names = {
            inputs: qsTr("Inputs"), presets: qsTr("Presets"),
            brightness: qsTr("Brightness"), contrast: qsTr("Contrast"), volume: qsTr("Volume")
        };
        const parts = config.blocks.map(b => names[b.type === "slider" ? b.setting : b.type]);
        return parts.length > 0 ? parts.join(", ") : qsTr("Empty");
    }

    padding: 14
    implicitHeight: row.implicitHeight + 2 * padding

    RowLayout {
        id: row
        width: parent.width
        spacing: 8

        Rectangle {
            implicitWidth: 12
            implicitHeight: 36
            radius: 6
            color: card.config.look.color
            Layout.rightMargin: 6
        }
        ColumnLayout {
            spacing: 2

            Text {
                text: card.config.name
                color: Theme.text
                elide: Text.ElideRight
                font { pixelSize: Theme.bodySize + 1; weight: Font.DemiBold }
                Layout.fillWidth: true
            }
            Text {
                text: card.summary
                color: Theme.textSoft
                elide: Text.ElideRight
                font.pixelSize: Theme.smallSize
                Layout.fillWidth: true
            }
        }
        Switch {
            text: checked ? qsTr("Shown") : qsTr("Hidden")
            checked: card.config.visible
            onToggled: Widgets.change(card.config.id, "visible", checked)
        }
        IconButton {
            iconName: "edit"
            label: qsTr("Edit")
            onClicked: card.editRequested()
        }
        IconButton {
            iconName: "copy"
            label: qsTr("Duplicate")
            onClicked: Widgets.duplicate(card.config.id)
        }
        IconButton {
            iconName: "trash"
            label: qsTr("Delete")
            onClicked: deleteDialog.open()
        }
    }

    Dialog {
        id: deleteDialog
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Delete “%1”?").arg(card.config.name)
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: Widgets.remove(card.config.id)

        Label { text: qsTr("To only take it off the desktop, hide it instead.") }
    }
}
