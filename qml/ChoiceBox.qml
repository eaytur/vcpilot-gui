import QtQuick
import QtQuick.Controls

// A combo box for choices of the form { value, text }.
ComboBox {
    id: box

    required property var choices
    required property var value
    signal chosen(value: var)

    textRole: "text"
    valueRole: "value"
    model: choices
    currentIndex: choices.findIndex(choice => choice.value === value)
    implicitWidth: 190
    onActivated: index => box.chosen(choices[index].value)
}
