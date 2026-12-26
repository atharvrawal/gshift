import QtQuick
import QtQuick.Layouts

// Changes one cell of the table.
Item {
    id: panel
    property var button: ({})       // an entry of backend.buttons
    property bool shifted: false
    readonly property var binding: (shifted ? button.shift : button.normal) ?? ({})
    readonly property bool isGshift: button.normal?.gshift ?? false
    property string tab: "keys"

    readonly property var mouseChoices: [
        { spec: "left-click", text: qsTr("Left click") },
        { spec: "right-click", text: qsTr("Right click") },
        { spec: "middle-click", text: qsTr("Middle click") },
        { spec: "macro once: left-click wait:40 left-click", text: backend.describe("macro once: left-click wait:40 left-click").text },
        { spec: "back", text: qsTr("Back") },
        { spec: "forward", text: qsTr("Forward") },
        { spec: "macro hold: scroll:1 wait:40", text: backend.describe("macro hold: scroll:1 wait:40").text, hint: qsTr("Keeps going while held") },
        { spec: "macro hold: scroll:-1 wait:40", text: backend.describe("macro hold: scroll:-1 wait:40").text, hint: qsTr("Keeps going while held") },
        { spec: "tilt-left", text: qsTr("Scroll left") },
        { spec: "tilt-right", text: qsTr("Scroll right") },
        { spec: "button-6", text: qsTr("Button 6"), hint: qsTr("Most games can’t see this one") },
        { spec: "button-7", text: qsTr("Button 7"), hint: qsTr("Most games can’t see this one") }
    ]
    readonly property var dpiChoices: [
        { spec: "dpi-up", text: qsTr("DPI up"), hint: qsTr("Next level, stops at the last") },
        { spec: "dpi-down", text: qsTr("DPI down"), hint: qsTr("Previous level, stops at the first") },
        { spec: "dpi-cycle", text: qsTr("Cycle DPI"), hint: qsTr("Next level, then back to the first") },
        { spec: "dpi-default", text: qsTr("Default DPI"), hint: qsTr("Back to the starting level") },
        { spec: "dpi-shift", text: qsTr("DPI shift"), hint: qsTr("Uses the shift level while held") }
    ].concat(shifted ? [] : [{ spec: "gshift", text: qsTr("G-shift"), hint: qsTr("While held, every button uses its second binding") }])

    function matchTab() {
        const spec = binding.spec ?? "off"
        if (mouseChoices.some(choice => choice.spec === spec) || binding.kind === "mouse") tab = "mouse"
        else tab = { media: "media", function: "dpi", macro: "macro" }[binding.kind] ?? "keys"
    }
    function set(spec) { backend.setBinding(button.index, shifted, spec) }
    function startRecording() {
        if (button.locked) return
        if (tab !== "macro") tab = "keys"
        recorder.active = !recorder.active
    }

    // Follow the selection, but not every edit, or choosing a scroll macro
    // would throw you out of the macro editor.
    readonly property string subject: button.index + (shifted ? "s" : "n")
    onSubjectChanged: { recorder.active = false; matchTab() }

    Recorder {
        id: recorder
        timing: panel.tab === "macro" && macro.timing
        onShortcut: spec => {
            if (panel.tab === "macro") {
                macro.add([spec])
            } else {
                panel.set(spec)
                active = false
            }
        }
        onStep: token => macro.add([token])
        onActiveChanged: win.recording = active
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Text {
                text: panel.shifted ? qsTr("%1, with G-shift held").arg(panel.button.name ?? "") : (panel.button.name ?? "")
                color: theme.text
                font.family: win.fontFamily
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            ActionButton {
                visible: panel.shifted && !panel.button.locked && panel.button.normal?.spec !== panel.binding.spec
                implicitHeight: 32
                text: qsTr("Same as without G-shift")
                onClicked: { panel.set(panel.button.normal.spec); panel.matchTab() }
            }
            Segmented {
                visible: !panel.button.locked
                options: [{ value: "keys", text: qsTr("Shortcut") }, { value: "macro", text: qsTr("Macro") },
                          { value: "mouse", text: qsTr("Mouse") }, { value: "media", text: qsTr("Media") },
                          { value: "dpi", text: panel.shifted ? qsTr("DPI") : qsTr("DPI and G-shift") },
                          { value: "off", text: qsTr("Nothing") }]
                current: panel.binding.kind === "off" && panel.tab === "off" ? "off" : panel.tab
                onPicked: value => {
                    recorder.active = false
                    panel.tab = value
                    if (value === "off") panel.set("off")
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Column {
                visible: panel.button.locked ?? false
                anchors.centerIn: parent
                spacing: 14
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("%1 is locked so you can’t lose it by accident.").arg(panel.button.name ?? "")
                    color: theme.dim
                    font.family: win.fontFamily
                    font.pixelSize: 14
                }
                ActionButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Unlock")
                    onClicked: backend.unlock(panel.button.index)
                }
            }

            Item {
                anchors.fill: parent
                visible: !panel.button.locked

                RowLayout {
                    // Recording is the quickest way to a shortcut, so it is here
                    // whatever the button does now.
                    id: quick
                    anchors { left: parent.left; right: parent.right }
                    visible: panel.tab !== "macro"
                    spacing: 12
                    ActionButton {
                        implicitHeight: 32
                        text: recorder.active ? qsTr("Listening. Press the shortcut") : qsTr("Press a shortcut on your keyboard")
                        on: recorder.active
                        onClicked: panel.startRecording()
                    }
                    Text {
                        Layout.fillWidth: true
                        text: panel.tab === "keys" ? qsTr("or click one below. F13 to F19 are usually free for your own desktop shortcuts.")
                            : panel.tab === "off" ? qsTr("or pick another kind above. For now this button does nothing.")
                            : qsTr("or pick one of these.")
                        color: theme.dim
                        elide: Text.ElideRight
                        font.family: win.fontFamily
                        font.pixelSize: 13
                    }
                }
                KeyboardPicker {
                    anchors { fill: parent; topMargin: quick.height + 8 }
                    visible: panel.tab === "keys"
                    shifted: panel.shifted
                    readonly property bool isKeys: panel.binding.kind === "keys"
                    mods: isKeys ? panel.binding.mods : []
                    key: isKeys ? panel.binding.key : ""
                    onModPicked: id => {
                        const next = mods.includes(id) ? mods.filter(mod => mod !== id) : mods.concat([id])
                        panel.set(next.concat(key ? [key] : []).join("+") || "off")
                    }
                    onKeyPicked: id => panel.set(id === key && mods.length ? mods.join("+") : mods.concat([id]).join("+"))
                }
                MacroEditor {
                    id: macro
                    anchors.fill: parent
                    visible: panel.tab === "macro"
                    binding: panel.binding
                    shifted: panel.shifted
                    recording: recorder.active
                    onEdited: spec => panel.set(spec)
                    onRecordClicked: panel.startRecording()
                }
                ChoiceGrid {
                    anchors { fill: parent; topMargin: quick.height + 10 }
                    visible: panel.tab === "mouse"
                    choices: panel.mouseChoices
                    current: panel.binding.spec ?? ""
                    shifted: panel.shifted
                    onPicked: spec => panel.set(spec)
                }
                ChoiceGrid {
                    anchors { fill: parent; topMargin: quick.height + 10 }
                    visible: panel.tab === "media"
                    choices: { translator.language; return backend.mediaKeys() }
                    current: panel.binding.spec ?? ""
                    shifted: panel.shifted
                    onPicked: spec => panel.set(spec)
                }
                ChoiceGrid {
                    anchors { fill: parent; topMargin: quick.height + 10 }
                    visible: panel.tab === "dpi"
                    choices: panel.dpiChoices
                    current: panel.binding.spec ?? ""
                    shifted: panel.shifted
                    onPicked: spec => panel.set(spec)
                }
            }
        }
    }
}
