import QtQuick

// The colours and the scale of one widget, from its "look".
QtObject {
    required property var look

    readonly property real unit: ({ small: 0.85, medium: 1, large: 1.25 })[look.size]
    readonly property bool dark: look.theme === "auto" ? Theme.dark : look.theme === "dark"
    readonly property color accent: look.color
    readonly property color foreground: dark ? "#f5f6f8" : "#16181d"
    readonly property color soft: dark ? "#b4b8c2" : "#555c69"
    readonly property color raised: dark ? "#1cffffff" : "#12000000"
    readonly property color hover: dark ? "#30ffffff" : "#20000000"
    /// Readable on the accent colour.
    readonly property color accentText: 0.299 * accent.r + 0.587 * accent.g + 0.114 * accent.b > 0.6 ? "#16181d" : "#ffffff"
}
