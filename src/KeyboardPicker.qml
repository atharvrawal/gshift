import QtQuick

// A keyboard to click. Modifiers stay down until clicked again.
Item {
    id: keyboard
    property var mods: []
    property string key
    property bool shifted: false
    signal modPicked(string id)
    signal keyPicked(string id)

    readonly property real unit: Math.min(width / 22.5, height / 7.25, 56)
    readonly property color ink: shifted ? theme.accent : theme.text
    readonly property color inkText: shifted ? theme.accentForeground : theme.background

    // [id, label, width in keys]. A bare number is a gap.
    readonly property var rows: [
        [2, ["f13", "F13", 1], ["f14", "F14", 1], ["f15", "F15", 1], ["f16", "F16", 1], .5,
         ["f17", "F17", 1], ["f18", "F18", 1], ["f19", "F19", 1], ["f20", "F20", 1], .5,
         ["f21", "F21", 1], ["f22", "F22", 1], ["f23", "F23", 1], ["f24", "F24", 1]],
        [["esc", "Esc", 1], 1, ["f1", "F1", 1], ["f2", "F2", 1], ["f3", "F3", 1], ["f4", "F4", 1], .5,
         ["f5", "F5", 1], ["f6", "F6", 1], ["f7", "F7", 1], ["f8", "F8", 1], .5,
         ["f9", "F9", 1], ["f10", "F10", 1], ["f11", "F11", 1], ["f12", "F12", 1], .25,
         ["printscreen", "PrtSc", 1], ["scrolllock", "ScrLk", 1], ["pause", "Pause", 1]],
        [["grave", "`", 1], ["1", "1", 1], ["2", "2", 1], ["3", "3", 1], ["4", "4", 1], ["5", "5", 1], ["6", "6", 1],
         ["7", "7", 1], ["8", "8", 1], ["9", "9", 1], ["0", "0", 1], ["minus", "-", 1], ["equal", "=", 1],
         ["backspace", "Backspace", 2], .25, ["insert", "Ins", 1], ["home", "Home", 1], ["pageup", "PgUp", 1], .25,
         ["numlock", "Num", 1], ["kpslash", "/", 1], ["kpasterisk", "*", 1], ["kpminus", "-", 1]],
        [["tab", "Tab", 1.5], ["q", "Q", 1], ["w", "W", 1], ["e", "E", 1], ["r", "R", 1], ["t", "T", 1], ["y", "Y", 1],
         ["u", "U", 1], ["i", "I", 1], ["o", "O", 1], ["p", "P", 1], ["leftbracket", "[", 1], ["rightbracket", "]", 1],
         ["backslash", "\\", 1.5], .25, ["delete", "Del", 1], ["end", "End", 1], ["pagedown", "PgDn", 1], .25,
         ["kp7", "7", 1], ["kp8", "8", 1], ["kp9", "9", 1], ["kpplus", "+", 1]],
        [["capslock", "Caps", 1.75], ["a", "A", 1], ["s", "S", 1], ["d", "D", 1], ["f", "F", 1], ["g", "G", 1],
         ["h", "H", 1], ["j", "J", 1], ["k", "K", 1], ["l", "L", 1], ["semicolon", ";", 1], ["quote", "'", 1],
         ["enter", "Enter", 2.25], 3.5, ["kp4", "4", 1], ["kp5", "5", 1], ["kp6", "6", 1]],
        [["shift", "Shift", 2.25], ["z", "Z", 1], ["x", "X", 1], ["c", "C", 1], ["v", "V", 1], ["b", "B", 1],
         ["n", "N", 1], ["m", "M", 1], ["comma", ",", 1], ["period", ".", 1], ["slash", "/", 1],
         ["rshift", "Shift", 2.75], 1.25, ["up", "↑", 1], 1.25,
         ["kp1", "1", 1], ["kp2", "2", 1], ["kp3", "3", 1], ["kpenter", "Enter", 1]],
        [["ctrl", "Ctrl", 1.25], ["super", "Super", 1.25], ["alt", "Alt", 1.25], ["space", "Space", 6.25],
         ["altgr", "AltGr", 1.25], ["rsuper", "Super", 1.25], ["menu", "Menu", 1.25], ["rctrl", "Ctrl", 1.25], .25,
         ["left", "←", 1], ["down", "↓", 1], ["right", "→", 1], .25,
         ["kp0", "0", 2], ["kpperiod", ".", 1]]
    ]
    readonly property var modifiers: ["ctrl", "shift", "alt", "super", "rctrl", "rshift", "altgr", "rsuper"]

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        width: 22.5 * keyboard.unit
        Repeater {
            model: keyboard.rows
            Row {
                id: row
                required property int index
                required property var modelData
                // Typing keys sit a touch below the function rows.
                topPadding: index === 2 ? keyboard.unit * .25 : 0
                Repeater {
                    model: row.modelData
                    Item {
                        id: slot
                        required property var modelData
                        readonly property bool gap: typeof modelData === "number"
                        readonly property string keyId: gap ? "" : modelData[0]
                        readonly property bool modifier: keyboard.modifiers.includes(keyId)
                        readonly property bool down: !gap && (modifier ? keyboard.mods.includes(keyId) : keyboard.key === keyId)
                        width: (gap ? modelData : modelData[2]) * keyboard.unit
                        height: keyboard.unit
                        Rectangle {
                            visible: !slot.gap
                            anchors { fill: parent; margins: 1.5 }
                            radius: Math.min(4, theme.radius + 2)
                            color: slot.down ? keyboard.ink : area.containsMouse ? theme.line : theme.raised
                            Text {
                                anchors.centerIn: parent
                                width: parent.width - 4
                                horizontalAlignment: Text.AlignHCenter
                                fontSizeMode: Text.HorizontalFit
                                minimumPixelSize: 7
                                text: slot.gap ? "" : slot.modelData[1]
                                color: slot.down ? keyboard.inkText : theme.text
                                font.family: win.fontFamily
                                font.pixelSize: Math.max(9, Math.min(14, keyboard.unit * .34))
                                font.weight: slot.down ? Font.DemiBold : Font.Normal
                            }
                            MouseArea {
                                id: area
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: slot.modifier ? keyboard.modPicked(slot.keyId) : keyboard.keyPicked(slot.keyId)
                            }
                        }
                    }
                }
            }
        }
    }
}
