import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A scrolling page with a title and room for buttons next to it.
ScrollView {
    id: page

    required property string title
    property string subtitle
    property alias actions: actionRow.data
    default property alias content: column.data

    contentWidth: availableWidth

    ColumnLayout {
        x: 28
        width: page.availableWidth - 56
        spacing: 20

        RowLayout {
            Layout.topMargin: 24
            spacing: 12

            ColumnLayout {
                spacing: 2

                Text {
                    text: page.title
                    color: Theme.text
                    font { pixelSize: Theme.titleSize; weight: Font.DemiBold }
                }
                Text {
                    text: page.subtitle
                    visible: text !== ""
                    color: Theme.textSoft
                    font.pixelSize: Theme.bodySize
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            RowLayout {
                id: actionRow
                spacing: 8
                Layout.alignment: Qt.AlignTop
            }
        }
        ColumnLayout {
            id: column
            spacing: 16
            Layout.fillWidth: true
            Layout.bottomMargin: 28
        }
    }
}
