import QtQuick

// A plain push button. The primary one is filled; there is at most one in view.
Rectangle {
    id: button
    property string text
    property bool primary: false
    property bool on: false     // for buttons that hold a state, such as Record
    signal clicked()

    implicitWidth: label.implicitWidth + 28
    implicitHeight: 34
    radius: theme.radius
    opacity: enabled ? 1 : .4
    color: primary || on ? theme.text : mouse.containsMouse ? theme.line : theme.raised
    border.width: activeFocus ? 2 : 0
    border.color: primary ? theme.warning : theme.text
    activeFocusOnTab: enabled
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onSpacePressed: clicked()

    Text {
        id: label
        anchors.centerIn: parent
        text: button.text
        color: button.primary || button.on ? theme.background : theme.text
        font.family: win.fontFamily
        font.pixelSize: 14
        font.weight: button.primary ? Font.DemiBold : Font.Normal
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: button.clicked()
    }
}
