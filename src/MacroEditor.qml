import QtQuick
import QtQuick.Layouts

// A macro as a row of steps. Keys clicked on the keyboard below, or recorded,
// are added after the chosen step, or at the end.
ColumnLayout {
    id: editor
    property var binding: ({})
    property bool shifted: false
    property bool recording: false
    property bool timing: false
    signal edited(string spec)
    signal recordClicked()

    readonly property bool isMacro: binding.kind === "macro"
    readonly property var steps: isMacro ? binding.steps : []
    readonly property var tokens: steps.map(step => step.text)
    property string repeat: isMacro ? binding.repeat : "once"
    property int chosen: -1
    property var mods: []
    onStepsChanged: if (chosen >= steps.length) chosen = -1

    function commit(next) { edited("macro " + repeat + ": " + next.join(" ")) }
    function add(added) {
        const next = tokens.slice()
        const at = chosen >= 0 ? chosen + 1 : next.length
        next.splice(at, 0, ...added)
        if (chosen >= 0) chosen += added.length
        commit(next)
    }
    function removeChosen() {
        if (chosen < 0) return
        const next = tokens.filter((_, i) => i !== chosen)
        chosen = Math.min(chosen, next.length - 1)
        commit(next)
    }
    function move(by) {
        const to = chosen + by
        if (chosen < 0 || to < 0 || to >= tokens.length) return
        const next = tokens.slice()
        next.splice(to, 0, next.splice(chosen, 1)[0])
        chosen = to
        commit(next)
    }
    spacing: 8

    Flow {
        Layout.fillWidth: true
        spacing: 8
        Segmented {
            options: [{ value: "once", text: qsTr("Run once") }, { value: "hold", text: qsTr("Repeat while held") }]
            current: editor.repeat
            onPicked: value => {
                editor.repeat = value
                if (editor.isMacro) editor.commit(editor.tokens)
            }
        }
        ActionButton {
            implicitHeight: 32
            text: editor.recording ? qsTr("Stop recording") : qsTr("Record")
            on: editor.recording
            onClicked: editor.recordClicked()
        }
        ActionButton {
            implicitHeight: 32
            text: qsTr("Keep my timing")
            on: editor.timing
            enabled: !editor.recording
            onClicked: editor.timing = !editor.timing
        }
        Field {
            id: wait
            width: 74
            text: "50"
            validator: IntValidator { bottom: 1; top: 65535 }
            onAccepted: if (acceptableInput) editor.add(["wait:" + parseInt(text)])
            Accessible.name: qsTr("Wait in milliseconds")
        }
        ActionButton {
            implicitHeight: 32
            text: qsTr("Add wait, ms")
            enabled: wait.acceptableInput
            onClicked: editor.add(["wait:" + parseInt(wait.text)])
        }
        ActionButton {
            implicitHeight: 32
            text: qsTr("Add click")
            onClicked: editor.add(["left-click"])
        }
        Field {
            id: typed
            width: 170
            placeholder: qsTr("Text to type")
            onAccepted: {
                const added = backend.stepsForText(text)
                if (added.length) { editor.add(added); text = "" }
            }
        }
        ActionButton {
            implicitHeight: 32
            text: qsTr("Add text")
            enabled: typed.text !== ""
            onClicked: typed.accepted()
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(92, Math.max(44, flow.height + 12))
        color: theme.well
        radius: theme.radius
        clip: true
        Text {
            visible: editor.steps.length === 0
            anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
            text: editor.recording ? qsTr("Recording. Press keys on your keyboard.")
                                   : qsTr("No steps yet. Click keys below, record them, or type some text.")
            color: theme.dim
            font.family: win.fontFamily
            font.pixelSize: 13
        }
        Flickable {
            id: scroll
            anchors { fill: parent; margins: 6; rightMargin: tools.visible ? tools.width + 14 : 6 }
            contentHeight: flow.height
            onContentHeightChanged: if (editor.chosen < 0) contentY = Math.max(0, contentHeight - height)
            Flow {
                id: flow
                width: parent.width
                spacing: 4
                Repeater {
                    model: editor.steps
                    Rectangle {
                        id: chip
                        required property int index
                        required property var modelData
                        width: content.width + 10
                        height: 32
                        radius: theme.radius
                        color: editor.chosen === index ? theme.line : "transparent"
                        Row {
                            id: content
                            anchors.centerIn: parent
                            spacing: 4
                            BindingLabel {
                                binding: ({ caps: chip.modelData.caps, text: "" })
                                shifted: editor.shifted
                                size: 12
                            }
                            Text {
                                visible: text !== ""
                                height: 23
                                verticalAlignment: Text.AlignVCenter
                                text: chip.modelData.label
                                color: chip.modelData.wait ? theme.dim : theme.text
                                font.family: win.fontFamily
                                font.pixelSize: 12
                            }
                        }
                        TapHandler { onTapped: editor.chosen = editor.chosen === chip.index ? -1 : chip.index }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }
                    }
                }
            }
        }
        Row {
            id: tools
            visible: editor.chosen >= 0
            anchors { right: parent.right; rightMargin: 6; verticalCenter: parent.verticalCenter }
            spacing: 4
            ActionButton { implicitHeight: 30; text: "←"; Accessible.name: qsTr("Move step earlier"); onClicked: editor.move(-1) }
            ActionButton { implicitHeight: 30; text: "→"; Accessible.name: qsTr("Move step later"); onClicked: editor.move(1) }
            ActionButton { implicitHeight: 30; text: qsTr("Remove"); onClicked: editor.removeChosen() }
        }
    }

    KeyboardPicker {
        Layout.fillWidth: true
        Layout.fillHeight: true
        mods: editor.mods
        shifted: editor.shifted
        onModPicked: id => editor.mods = editor.mods.includes(id) ? editor.mods.filter(mod => mod !== id) : editor.mods.concat([id])
        onKeyPicked: id => {
            editor.add([editor.mods.concat([id]).join("+")])
            editor.mods = []
        }
    }
}
