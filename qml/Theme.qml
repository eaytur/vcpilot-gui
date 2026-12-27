pragma Singleton
import QtQuick

// Colours and sizes of the main window. Widgets have their own, see WidgetView.
QtObject {
    // Some Linux desktops do not say. The controls are dark then.
    readonly property bool dark: Application.styleHints.colorScheme !== Qt.ColorScheme.Light

    readonly property color window: dark ? "#1c1c1f" : "#f4f5f7"
    readonly property color card: dark ? "#29292d" : "#ffffff"
    readonly property color border: dark ? "#3a3a40" : "#e1e3e8"
    readonly property color text: dark ? "#f3f4f6" : "#1a1c20"
    readonly property color textSoft: dark ? "#a9adb6" : "#5b6270"
    readonly property color accent: dark ? "#60a5fa" : "#2563eb"
    readonly property color accentSoft: dark ? "#263650" : "#e4edff"
    readonly property color warning: dark ? "#fbbf24" : "#92560a"
    readonly property color warningSoft: dark ? "#3a3222" : "#fdf3dc"

    readonly property int titleSize: 26
    readonly property int headingSize: 17
    readonly property int bodySize: 14
    readonly property int smallSize: 12
}
