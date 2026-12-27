import QtQuick
import QtQuick.Layouts

// A title with an explanation on the left, and the control on the right.
Card {
    id: setting

    required property string title
    property string description
    default property alias control: row.data

    padding: 16
    implicitHeight: row.implicitHeight + 2 * padding

    RowLayout {
        id: row
        width: parent.width
        spacing: 16

        ColumnLayout {
            spacing: 2
            Layout.fillWidth: true

            Text {
                text: setting.title
                color: Theme.text
                font { pixelSize: Theme.bodySize; weight: Font.DemiBold }
                Layout.fillWidth: true
            }
            Text {
                text: setting.description
                visible: text !== ""
                color: Theme.textSoft
                font.pixelSize: Theme.smallSize
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }
}
