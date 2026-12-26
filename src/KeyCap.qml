import QtQuick

// A key as it looks on a keyboard. The G-shift layer's caps are in the accent.
Rectangle {
    id: cap
    property string text
    property bool shifted: false
    property int size: 14

    implicitWidth: Math.max(implicitHeight, label.implicitWidth + size)
    implicitHeight: Math.round(size * 1.9)
    radius: Math.min(4, theme.radius + 2)
    color: shifted ? Qt.darker(theme.accent, 1.45) : theme.line
    Rectangle {
        // The top face, a little shorter than the key's side below it.
        anchors { fill: parent; bottomMargin: 3 }
        radius: parent.radius
        color: cap.shifted ? theme.accent : theme.raised
        border.width: cap.shifted ? 0 : 1
        border.color: theme.line
        Text {
            id: label
            anchors.centerIn: parent
            text: cap.text
            color: cap.shifted ? theme.accentForeground : theme.text
            font.family: win.fontFamily
            font.pixelSize: cap.size
        }
    }
}
