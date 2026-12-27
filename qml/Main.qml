pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    property string page: "widgets"

    function editWidget(id: string) {
        openEditor(Widgets.get(id));
    }

    function openEditor(draft: var) {
        editorLoader.active = false;
        editorLoader.setSource("WidgetEditor.qml", { draft: draft });
        editorLoader.active = true;
    }

    width: 1040
    height: 720
    minimumWidth: 820
    minimumHeight: 560
    title: App.demo ? qsTr("Simulated monitors") : "vcpilot"
    color: Theme.window
    onClosing: App.mainWindowClosed()

    Component.onCompleted: {
        if (Widgets.list.length === 0)
            page = "monitors";
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        visible: !editorLoader.active

        Sidebar {
            page: window.page
            onSelected: page => window.page = page
            Layout.fillHeight: true
        }
        Loader {
            Layout.fillWidth: true
            Layout.fillHeight: true
            sourceComponent: ({ monitors: monitorsPage, widgets: widgetsPage, settings: settingsPage })[window.page]
        }
    }

    Component {
        id: monitorsPage
        MonitorsPage { onCreateRequested: draft => window.openEditor(draft) }
    }
    Component {
        id: widgetsPage
        WidgetsPage { onEditRequested: draft => window.openEditor(draft) }
    }
    Component {
        id: settingsPage
        SettingsPage {}
    }

    Loader {
        id: editorLoader
        anchors.fill: parent
        active: false
    }
    Connections {
        target: editorLoader.item
        ignoreUnknownSignals: true

        function onDone() {
            window.page = "widgets";
            editorLoader.active = false;
        }
        function onCanceled() {
            editorLoader.active = false;
        }
    }
}
