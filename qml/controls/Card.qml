import QtQuick

Rectangle {
    id: card

    default property alias content: inner.data
    property int padding: 20

    implicitWidth: inner.childrenRect.width + 2 * padding
    implicitHeight: inner.childrenRect.height + 2 * padding
    radius: 12
    color: Theme.card
    border.color: Theme.border

    Item {
        id: inner
        anchors.fill: parent
        anchors.margins: card.padding
    }
}
