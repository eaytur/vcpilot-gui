import QtQuick

// The "slider" block of a widget.
Item {
    id: block

    required property var config
    required property var monitors
    required property WidgetView view

    readonly property var info: ({
        brightness: { label: qsTr("Brightness"), icon: "sun" },
        contrast: { label: qsTr("Contrast"), icon: "contrast" },
        volume: { label: qsTr("Volume"), icon: "volume" }
    })[config.setting]
    readonly property var controls: monitors.map(m => m[config.setting]).filter(c => c.supported)
    readonly property var first: controls.length > 0 ? controls[0] : null

    implicitHeight: slider.implicitHeight

    WidgetSlider {
        id: slider
        width: parent.width
        known: block.first !== null && block.first.value >= 0
        value: block.first ? Math.max(0, block.first.value) : 0
        label: block.info.label
        iconName: block.info.icon
        accent: block.view.accent
        foreground: block.view.foreground
        track: block.view.raised
        unit: block.view.unit
        onMoved: block.controls.forEach(control => control.set(value))
    }
}
