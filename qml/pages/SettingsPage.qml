import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollPage {
    title: qsTr("Settings")

    SettingRow {
        title: qsTr("Start with Windows")
        description: App.canStartWithWindows ? qsTr("Your widgets come back by themselves after a restart.")
                                             : qsTr("Not available with simulated monitors.")
        Layout.fillWidth: true

        Switch {
            enabled: App.canStartWithWindows
            checked: App.startWithWindows
            Accessible.name: qsTr("Start with Windows")
            onToggled: App.startWithWindows = checked
        }
    }
    SettingRow {
        title: qsTr("Theme")
        description: qsTr("Widgets follow this too, unless they have their own theme.")
        Layout.fillWidth: true

        ComboBox {
            textRole: "text"
            valueRole: "value"
            model: [
                { value: "auto", text: qsTr("Same as Windows") },
                { value: "light", text: qsTr("Light") },
                { value: "dark", text: qsTr("Dark") }
            ]
            Accessible.name: qsTr("Theme")
            Component.onCompleted: currentIndex = indexOfValue(App.theme)
            onActivated: App.theme = currentValue
        }
    }
    Text {
        text: qsTr("vcpilot %1. Monitors are controlled by libvcpilot.").arg(App.version)
        color: Theme.textSoft
        font.pixelSize: Theme.smallSize
    }
}
