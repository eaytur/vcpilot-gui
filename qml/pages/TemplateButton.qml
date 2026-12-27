import QtQuick
import QtQuick.Controls.FluentWinUI3
import QtQuick.Layouts

AbstractButton {
    id: button

    required property string iconName
    required property string description

    padding: 16
    Accessible.description: description

    background: Rectangle {
        radius: 12
        color: button.hovered ? Theme.accentSoft : Theme.card
        border.color: button.hovered || button.visualFocus ? Theme.accent : Theme.border
        border.width: button.visualFocus ? 2 : 1
    }
    contentItem: ColumnLayout {
        spacing: 4

        Icon {
            name: button.iconName
            color: Theme.accent
            size: 24
            Layout.bottomMargin: 6
        }
        Text {
            text: button.text
            color: Theme.text
            font { pixelSize: Theme.bodySize; weight: Font.DemiBold }
            Layout.fillWidth: true
        }
        Text {
            text: button.description
            color: Theme.textSoft
            font.pixelSize: Theme.smallSize
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
