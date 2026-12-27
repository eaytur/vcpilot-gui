import QtQuick

// A widget on the desktop. Drag it anywhere to move it, right click for a menu.
Window {
    id: window

    required property var config

    title: config.name
    color: "transparent"
    width: Math.ceil(view.implicitWidth)
    height: Math.ceil(view.implicitHeight)

    WidgetView {
        id: view
        anchors.fill: parent
        config: window.config

        DragHandler {
            target: null
            enabled: !window.config.locked
            cursorShape: active ? Qt.ClosedHandCursor : undefined
            // Sliders and buttons keep the mouse when they have it.
            grabPermissions: PointerHandler.ApprovesTakeOverByAnything
            onActiveChanged: active ? Widgets.beginDrag(window.config.id) : Widgets.endDrag()
            onCentroidChanged: if (active) Widgets.drag()
        }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: Widgets.showMenu(window.config.id)
        }
    }
}
