import QtQuick

// Ready-made actions. choices is [{spec, text, hint}].
Flickable {
    id: grid
    property var choices: []
    property string current
    property bool shifted: false
    signal picked(string spec)
    contentHeight: flow.height
    clip: true

    Flow {
        id: flow
        width: grid.width
        spacing: 6
        Repeater {
            model: grid.choices
            Rectangle {
                id: choice
                required property var modelData
                readonly property bool chosen: grid.current === modelData.spec
                readonly property color ink: chosen ? (grid.shifted ? theme.accentForeground : theme.background) : theme.text
                width: Math.floor((flow.width - 6 * (columns - 1)) / columns)
                readonly property int columns: Math.max(2, Math.floor(flow.width / 215))
                height: grid.choices.some(other => other.hint) ? 54 : 40
                radius: theme.radius
                color: chosen ? (grid.shifted ? theme.accent : theme.text) : area.containsMouse ? theme.line : theme.raised
                border.width: activeFocus ? 2 : 0
                border.color: theme.warning
                activeFocusOnTab: true
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.text
                Keys.onReturnPressed: grid.picked(modelData.spec)
                Keys.onSpacePressed: grid.picked(modelData.spec)
                Column {
                    id: texts
                    anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 12 }
                    spacing: 2
                    Text {
                        width: parent.width
                        text: choice.modelData.text
                        color: choice.ink
                        font.family: win.fontFamily
                        font.pixelSize: 14
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        visible: text !== ""
                        text: choice.modelData.hint ?? ""
                        color: choice.ink
                        opacity: .72
                        font.family: win.fontFamily
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: grid.picked(choice.modelData.spec)
                }
            }
        }
    }
}
