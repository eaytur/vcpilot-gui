pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollPage {
    id: page

    signal editRequested(draft: var)

    /// New widgets start with an external monitor, because only those can
    /// switch inputs.
    function newWidget(template: string) {
        const monitor = Monitors.list.find(m => !m.builtIn) ?? Monitors.list[0];
        editRequested(Widgets.draft(template, monitor?.id ?? "", monitor?.input.value ?? -1));
    }

    title: qsTr("Widgets")
    subtitle: qsTr("Drag a widget on the desktop to move it. Right click it for more.")

    Text {
        text: qsTr("Add a widget")
        color: Theme.text
        font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
    }
    GridLayout {
        columns: Math.max(2, Math.floor(page.availableWidth / 190))
        columnSpacing: 12
        rowSpacing: 12
        uniformCellWidths: true
        Layout.fillWidth: true

        Repeater {
            model: [
                { template: "inputs", icon: "input", name: qsTr("Input switcher"), text: qsTr("Buttons such as PC and PS5") },
                { template: "sliders", icon: "settings", name: qsTr("Monitor control"), text: qsTr("Brightness, contrast, volume") },
                { template: "presets", icon: "moon", name: qsTr("Day and night"), text: qsTr("One click for all monitors") },
                { template: "empty", icon: "plus", name: qsTr("Your own"), text: qsTr("Start with an empty widget") }
            ]

            TemplateButton {
                required property var modelData

                iconName: modelData.icon
                text: modelData.name
                description: modelData.text
                Layout.fillWidth: true
                Layout.fillHeight: true
                onClicked: page.newWidget(modelData.template)
            }
        }
    }

    Text {
        visible: Widgets.list.length > 0
        text: qsTr("Your widgets")
        color: Theme.text
        font { pixelSize: Theme.headingSize; weight: Font.DemiBold }
        Layout.topMargin: 8
    }
    Repeater {
        model: Widgets.list

        WidgetCard {
            required property var modelData

            config: modelData
            Layout.fillWidth: true
            onEditRequested: page.editRequested(Widgets.get(modelData.id))
        }
    }
}
