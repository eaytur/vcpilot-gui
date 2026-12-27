import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Chooses an input by name, or by number when the monitor uses its own.
RowLayout {
    id: inputEditor

    required property int value
    required property Monitor monitor
    property bool custom: !Monitors.commonInputs.some(input => input.value === value)

    signal chosen(value: int)

    function choose(value: int) {
        inputEditor.value = value;
        chosen(value);
    }

    spacing: 8

    ChoiceBox {
        choices: [
            ...Monitors.commonInputs.map(input => ({ value: input.value, text: input.name })),
            { value: -1, text: qsTr("Other number") }
        ]
        value: inputEditor.custom ? -1 : inputEditor.value
        Accessible.name: qsTr("Input")
        onChosen: value => {
            inputEditor.custom = value < 0;
            if (value > 0)
                inputEditor.choose(value);
        }
    }
    SpinBox {
        visible: inputEditor.custom
        from: 1
        to: 255
        editable: true
        value: inputEditor.value
        Accessible.name: qsTr("Input number")
        onValueModified: inputEditor.choose(value)
    }
    Item { Layout.fillWidth: true }
    Button {
        text: qsTr("Try it")
        enabled: inputEditor.monitor !== null && inputEditor.monitor.input.value >= 0
                 && inputEditor.monitor.input.value !== inputEditor.value && inputEditor.monitor.trySecondsLeft === 0
        onClicked: tryDialog.open()
    }

    Dialog {
        id: tryDialog
        anchors.centerIn: Overlay.overlay
        width: 440
        modal: true
        title: qsTr("Try %1?").arg(Monitors.inputName(inputEditor.value))
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: inputEditor.monitor.tryInput(inputEditor.value)

        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("%1 switches now, and back after 10 seconds. The screen may stay black during that time. "
                       + "Some monitors ignore the way back. If yours does, use the input button on the monitor itself.")
                  .arg(inputEditor.monitor?.name ?? "")
        }
    }
}
