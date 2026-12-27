import QtQuick
import QtQuick.Layouts

// A calm message, with an optional button inside.
Rectangle {
    id: hint

    property string text
    default property alias actions: row.data

    implicitHeight: row.implicitHeight + 20
    radius: 8
    color: Theme.warningSoft

    RowLayout {
        id: row
        anchors { fill: parent; leftMargin: 12; rightMargin: 12; topMargin: 10; bottomMargin: 10 }
        spacing: 10

        Icon {
            name: "warning"
            color: Theme.warning
            size: 18
        }
        Text {
            text: hint.text
            color: Theme.warning
            font.pixelSize: Theme.bodySize
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
