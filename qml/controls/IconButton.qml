import QtQuick
import QtQuick.Controls.FluentWinUI3

ToolButton {
    id: button

    required property string iconName
    /// What the button does. Shown as a tool tip and read by screen readers.
    required property string label
    property color iconColor: Theme.text

    implicitWidth: 36
    implicitHeight: 36
    opacity: enabled ? 1 : 0.4
    Accessible.name: label
    ToolTip.text: label
    ToolTip.visible: hovered || visualFocus
    ToolTip.delay: 600

    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: button.iconName
            color: button.iconColor
            size: 18
        }
    }
}
