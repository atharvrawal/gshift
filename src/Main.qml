import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1180
    height: 860
    minimumWidth: 820
    minimumHeight: 700
    visible: true
    title: "gshift"
    color: theme.background

    Material.theme: theme.dark ? Material.Dark : Material.Light
    Material.accent: theme.text
    Material.roundedScale: theme.radius

    readonly property string fontFamily: "Adwaita Sans"
    property string page: "buttons"
    property bool recording: false
    property bool helpVisible: false
    property bool closing: false
    readonly property bool ready: backend.status === "ready"
    readonly property bool typing: activeFocusItem instanceof TextInput
    // Plain keys are left alone while typing, and while recording every key is.
    readonly property bool keysFree: !recording && !typing && !closing

    function say(message, isError) {
        toast.text = message
        toast.isError = isError
        toast.visible = true
        toastTimer.interval = isError ? 9000 : 4000
        toastTimer.restart()
    }

    Connections {
        target: backend
        function onNotice(message, isError) {
            win.say(message, isError)
            if (win.closing && !isError && backend.changes === 0) Qt.quit()
            if (isError) win.closing = false
        }
    }
    onClosing: event => {
        if (backend.changes > 0 && ready) {
            event.accepted = false
            closing = true
        }
    }

    // A mouse button may well be bound to a bare letter, and pressing it here to
    // try it must not quit the app, so only shortcuts with Ctrl change anything.
    Shortcut { sequences: ["Ctrl+Q"]; enabled: !win.recording; context: Qt.ApplicationShortcut; onActivated: win.close() }
    Shortcut { sequences: [StandardKey.Save]; enabled: !win.recording; context: Qt.ApplicationShortcut; onActivated: backend.save() }
    Shortcut { sequences: [StandardKey.Undo]; enabled: !win.recording && !win.typing; context: Qt.ApplicationShortcut; onActivated: backend.undo() }
    Shortcut { sequences: ["Ctrl+Shift+Z", "Ctrl+Y"]; enabled: !win.recording && !win.typing; context: Qt.ApplicationShortcut; onActivated: backend.redo() }
    Shortcut { sequences: ["Ctrl+1"]; enabled: !win.recording; context: Qt.ApplicationShortcut; onActivated: win.page = "buttons" }
    Shortcut { sequences: ["Ctrl+2"]; enabled: !win.recording; context: Qt.ApplicationShortcut; onActivated: win.page = "dpi" }
    Shortcut { sequences: ["Ctrl+3"]; enabled: !win.recording; context: Qt.ApplicationShortcut; onActivated: win.page = "presets" }
    Shortcut { sequences: ["Ctrl+R"]; enabled: !win.recording && win.page === "buttons" && win.ready; context: Qt.ApplicationShortcut; onActivated: buttonsPage.record() }
    Shortcut { sequences: ["Ctrl+Up"]; enabled: win.keysFree && win.page === "buttons"; context: Qt.ApplicationShortcut; onActivated: buttonsPage.step(-1) }
    Shortcut { sequences: ["Ctrl+Down"]; enabled: win.keysFree && win.page === "buttons"; context: Qt.ApplicationShortcut; onActivated: buttonsPage.step(1) }
    Shortcut { sequences: ["Ctrl+Left"]; enabled: win.keysFree && win.page === "buttons"; context: Qt.ApplicationShortcut; onActivated: buttonsPage.pick(buttonsPage.selected, false) }
    Shortcut { sequences: ["Ctrl+Right"]; enabled: win.keysFree && win.page === "buttons"; context: Qt.ApplicationShortcut; onActivated: buttonsPage.pick(buttonsPage.selected, true) }
    Shortcut { sequences: ["?", "F1"]; enabled: win.keysFree; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequences: ["Escape"]; enabled: !win.recording && (win.helpVisible || win.closing); context: Qt.ApplicationShortcut; onActivated: win.helpVisible = win.closing = false }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors { fill: parent; margins: 18; topMargin: 12 }
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors { top: parent.top; bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
            width: Math.min(parent.width, 1320)
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 24
                Repeater {
                    model: [{ id: "buttons", text: qsTr("Buttons") }, { id: "dpi", text: qsTr("DPI") }, { id: "presets", text: qsTr("Presets") }]
                    Item {
                        id: tab
                        required property var modelData
                        readonly property bool chosen: win.page === modelData.id
                        implicitWidth: tabLabel.implicitWidth
                        implicitHeight: 36
                        activeFocusOnTab: true
                        Accessible.role: Accessible.PageTab
                        Accessible.name: modelData.text
                        Keys.onReturnPressed: win.page = modelData.id
                        Keys.onSpacePressed: win.page = modelData.id
                        Text {
                            id: tabLabel
                            anchors.centerIn: parent
                            text: tab.modelData.text
                            color: tab.chosen || tabMouse.containsMouse ? theme.text : theme.dim
                            font.family: win.fontFamily
                            font.pixelSize: 16
                            font.weight: tab.chosen ? Font.DemiBold : Font.Normal
                        }
                        Rectangle {
                            visible: tab.chosen || tab.activeFocus
                            anchors { bottom: parent.bottom; left: tabLabel.left; right: tabLabel.right }
                            height: 2
                            color: tab.activeFocus ? theme.warning : theme.text
                        }
                        MouseArea {
                            id: tabMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: win.page = tab.modelData.id
                        }
                    }
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: !win.ready ? (backend.buttons.length ? qsTr("The mouse is unplugged") : "") : backend.saving ? qsTr("Saving") : backend.changes ? qsTr("%n changes not on the mouse yet", "", backend.changes)
                                                                                              : qsTr("Everything is on the mouse")
                    color: backend.changes || !win.ready ? theme.warning : theme.dim
                    elide: Text.ElideRight
                    Layout.maximumWidth: 320
                    font.family: win.fontFamily
                    font.pixelSize: 13
                }
                Row {
                    spacing: 8
                    ActionButton {
                        text: qsTr("Discard")
                        visible: win.ready && backend.changes > 0 && !backend.saving
                        onClicked: backend.revert()
                    }
                    ActionButton {
                        text: qsTr("Save to mouse")
                        primary: true
                        enabled: win.ready && backend.changes > 0 && !backend.saving
                        onClicked: backend.save()
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                // An unplugged mouse doesn't throw away what you were editing.
                readonly property bool usable: win.ready || backend.buttons.length > 0

                ButtonsPage { id: buttonsPage; anchors.fill: parent; visible: parent.usable && win.page === "buttons" }
                DpiPage { anchors.fill: parent; visible: parent.usable && win.page === "dpi" }
                PresetsPage { anchors.fill: parent; visible: parent.usable && win.page === "presets" }

                Column {
                    visible: !parent.usable && backend.status !== "loading"
                    anchors.centerIn: parent
                    width: Math.min(parent.width, 460)
                    spacing: 8
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: backend.status === "missing" ? qsTr("Plug in your G402") : qsTr("Can’t read the mouse")
                        color: theme.text
                        font.family: win.fontFamily
                        font.pixelSize: 22
                        font.weight: Font.DemiBold
                    }
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        text: backend.status === "missing" ? qsTr("Its buttons show up here as soon as it’s connected.") : backend.statusMessage
                        color: theme.dim
                        font.family: win.fontFamily
                        font.pixelSize: 14
                    }
                }
            }
        }
    }

    Rectangle {
        id: toast
        property alias text: toastText.text
        property bool isError: false
        visible: false
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 24 }
        width: Math.min(parent.width - 48, toastText.implicitWidth + 36)
        height: toastText.height + 22
        radius: theme.radius
        color: isError ? theme.warning : theme.text
        Text {
            id: toastText
            anchors.centerIn: parent
            width: Math.min(implicitWidth, win.width - 84)
            wrapMode: Text.Wrap
            color: theme.background
            font.family: win.fontFamily
            font.pixelSize: 14
        }
        Timer { id: toastTimer; onTriggered: toast.visible = false }
        TapHandler { onTapped: toast.visible = false }
    }

    component Sheet: Rectangle {
        id: sheet
        default property alias content: body.data
        signal dismissed()
        anchors.fill: parent
        color: Qt.alpha(theme.background, .8)
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: sheet.dismissed() }
        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 520)
            height: body.height + 48
            radius: theme.radius
            color: theme.background
            border.color: theme.line
            MouseArea { anchors.fill: parent }
            Column { id: body; x: 24; y: 24; width: parent.width - 48; spacing: 16 }
        }
    }

    Sheet {
        visible: win.closing
        onDismissed: win.closing = false
        Text {
            width: parent.width
            text: qsTr("Save your changes to the mouse?")
            color: theme.text
            wrapMode: Text.Wrap
            font.family: win.fontFamily
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }
        Row {
            spacing: 8
            ActionButton { text: qsTr("Save to mouse"); primary: true; enabled: !backend.saving; onClicked: backend.save() }
            ActionButton { text: qsTr("Discard and close"); onClicked: Qt.quit() }
            ActionButton { text: qsTr("Keep editing"); onClicked: win.closing = false }
        }
    }

    Sheet {
        visible: win.helpVisible
        onDismissed: win.helpVisible = false
        Repeater {
            model: [
                ["Ctrl+S", qsTr("Save to mouse")], ["Ctrl+R", qsTr("Press a shortcut to record it")],
                ["Ctrl+↑ ↓", qsTr("Previous or next button")], ["Ctrl+← →", qsTr("On its own, or with G-shift")],
                ["Ctrl+Z", qsTr("Undo")], ["Ctrl+Shift+Z", qsTr("Redo")], ["Ctrl+1 2 3", qsTr("Buttons, DPI, Presets")],
                ["Ctrl+Q", qsTr("Quit")], ["?", qsTr("Show or hide this")]
            ]
            Row {
                required property var modelData
                Text { width: 150; text: modelData[0]; color: theme.text; font.family: win.fontFamily; font.pixelSize: 14; font.weight: Font.DemiBold }
                Text { text: modelData[1]; color: theme.text; font.family: win.fontFamily; font.pixelSize: 14 }
            }
        }
    }
}
