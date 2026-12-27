import QtQuick
import QtQuick.Controls

// Asks before an input is tried, because the screen may go black.
Dialog {
    id: dialog

    required property Monitor monitor
    required property int input

    anchors.centerIn: Overlay.overlay
    width: 440
    modal: true
    title: qsTr("Try %1?").arg(Monitors.inputName(input))
    standardButtons: Dialog.Ok | Dialog.Cancel
    onAccepted: monitor.tryInput(input)

    Label {
        width: parent.width
        wrapMode: Text.WordWrap
        text: qsTr("%1 switches now, and back after 10 seconds. The screen may stay black during that time. "
                   + "Some monitors ignore the way back. If yours does, use the input button on the monitor itself.")
              .arg(dialog.monitor?.name ?? "")
    }
}
