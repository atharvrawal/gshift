import QtQuick

// A one-line text field.
Rectangle {
    id: field
    property alias text: input.text
    property alias validator: input.validator
    property alias acceptableInput: input.acceptableInput
    property alias editing: input.activeFocus
    property string placeholder
    signal accepted()
    signal finished()

    implicitWidth: 160
    implicitHeight: 32
    radius: theme.radius
    color: theme.well
    border.width: input.activeFocus ? 2 : 1
    border.color: input.activeFocus ? theme.text : theme.line
    clip: true

    TextInput {
        id: input
        anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
        verticalAlignment: TextInput.AlignVCenter
        color: theme.text
        selectionColor: theme.text
        selectedTextColor: theme.background
        selectByMouse: true
        activeFocusOnTab: true
        font.family: win.fontFamily
        font.pixelSize: 14
        onAccepted: field.accepted()
        onActiveFocusChanged: if (!activeFocus) field.finished()
        Keys.onEscapePressed: focus = false
    }
    Text {
        visible: input.text === "" && !input.activeFocus
        anchors { left: input.left; verticalCenter: parent.verticalCenter }
        text: field.placeholder
        color: theme.dim
        font: input.font
    }
}
