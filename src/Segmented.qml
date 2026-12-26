import QtQuick

// Pick one of a few. options is [{value, text}].
Row {
    id: control
    property var options: []
    property var current
    signal picked(var value)
    spacing: 2

    Repeater {
        model: control.options
        Rectangle {
            id: option
            required property var modelData
            readonly property bool chosen: control.current === modelData.value
            implicitWidth: label.implicitWidth + 24
            implicitHeight: 32
            radius: theme.radius
            color: chosen ? theme.text : mouse.containsMouse ? theme.line : theme.raised
            border.width: activeFocus ? 2 : 0
            border.color: theme.warning
            activeFocusOnTab: true
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.text
            Accessible.checked: chosen
            Keys.onReturnPressed: control.picked(modelData.value)
            Keys.onSpacePressed: control.picked(modelData.value)
            Text {
                id: label
                anchors.centerIn: parent
                text: option.modelData.text
                color: option.chosen ? theme.background : theme.text
                font.family: win.fontFamily
                font.pixelSize: 14
            }
            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: control.picked(option.modelData.value)
            }
        }
    }
}
