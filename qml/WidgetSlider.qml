import QtQuick
import QtQuick.Controls.Basic

// One monitor setting as a thick, easy to grab bar.
Slider {
    id: slider

    required property string iconName
    required property string label
    required property color accent
    required property color foreground
    required property color track
    property real unit: 1
    /// False until the monitor has told its value.
    property bool known: true

    from: 0
    to: 100
    stepSize: 1
    padding: 0
    implicitHeight: 40 * unit
    wheelEnabled: true
    enabled: known
    Accessible.name: label

    background: Rectangle {
        radius: 10 * slider.unit
        color: slider.track
        border.width: slider.visualFocus ? 2 : 0
        border.color: slider.foreground

        Rectangle {
            height: parent.height
            width: Math.max(parent.radius * 2, slider.visualPosition * parent.width)
            visible: slider.known
            radius: parent.radius
            color: Qt.alpha(slider.accent, slider.hovered || slider.pressed ? 0.62 : 0.5)
        }
        Icon {
            anchors { left: parent.left; leftMargin: 12 * slider.unit; verticalCenter: parent.verticalCenter }
            name: slider.iconName
            color: slider.foreground
            size: 18 * slider.unit
        }
        Text {
            anchors { left: parent.left; leftMargin: 40 * slider.unit; verticalCenter: parent.verticalCenter }
            text: slider.label
            color: slider.foreground
            font.pixelSize: 13 * slider.unit
        }
        Text {
            anchors { right: parent.right; rightMargin: 12 * slider.unit; verticalCenter: parent.verticalCenter }
            text: slider.known ? slider.value + "%" : "–"
            color: slider.foreground
            font { pixelSize: 13 * slider.unit; weight: Font.DemiBold }
        }
    }
    handle: null
}
