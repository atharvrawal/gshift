import QtQuick

// One cell of the table: what one button does in one layer.
Rectangle {
    id: cell
    property var binding: ({})
    property bool shifted: false
    property bool selected: false
    property bool changed: false
    property bool live: false       // the mouse is running this binding right now
    signal picked()

    radius: theme.radius
    color: live ? theme.line : mouse.containsMouse ? theme.raised : theme.well
    border.width: selected || activeFocus ? 2 : 0
    border.color: shifted ? theme.accent : theme.text
    activeFocusOnTab: true
    clip: true
    Accessible.role: Accessible.Button
    Accessible.name: (binding.caps ?? []).join(" ") || (binding.text ?? "")
    Keys.onReturnPressed: picked()
    Keys.onSpacePressed: picked()

    BindingLabel {
        anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
        binding: cell.binding
        shifted: cell.shifted
        size: Math.max(9, Math.min(13, Math.floor((cell.height - 5) / 1.9)))
        maxTextWidth: cell.width - 24
    }
    Rectangle {
        // Not on the mouse yet.
        visible: cell.changed
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom; margins: cell.border.width }
        width: 3
        color: theme.warning
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: cell.picked()
    }
}
