import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Tells which input the monitor reports now, and counts down while an input
// is being tried.
ColumnLayout {
    id: status

    required property Monitor monitor
    readonly property int input: monitor.input.value

    Label {
        visible: status.monitor.trySecondsLeft === 0
        color: Theme.textSoft
        wrapMode: Text.WordWrap
        text: !status.monitor.input.supported ? qsTr("This monitor cannot switch inputs by software.")
              : status.input < 0 ? qsTr("The monitor has not told its input yet.")
              : qsTr("The monitor now reports %1, which is number %2.").arg(Monitors.inputName(status.input)).arg(status.input)
        Layout.fillWidth: true
    }
    Hint {
        visible: status.monitor.trySecondsLeft > 0
        text: qsTr("Trying %1. Going back in %2 s.").arg(Monitors.inputName(status.input)).arg(status.monitor.trySecondsLeft)
        Layout.fillWidth: true

        Button {
            text: qsTr("Stay here")
            onClicked: status.monitor.keepInput()
        }
    }
    Hint {
        visible: status.monitor.problem !== ""
        text: status.monitor.problem
        Layout.fillWidth: true
    }
}
