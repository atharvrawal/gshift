import QtQuick
import QtQuick.Layouts

// The mouse has room for one profile, so the rest live here.
Flickable {
    id: page
    contentHeight: column.height
    clip: true

    function load(name) {
        backend.loadPreset(name)
        win.say(qsTr("Loaded “%1”. Save to put it on the mouse.").arg(name), false)
    }

    component Label: Text {
        color: theme.dim
        font.family: win.fontFamily
        font.pixelSize: 13
        wrapMode: Text.Wrap
    }
    component Heading: Text {
        color: theme.text
        font.family: win.fontFamily
        font.pixelSize: 17
        font.weight: Font.DemiBold
    }
    component Line: Rectangle {
        id: line
        property string name
        default property alias actions: actions.data
        Layout.fillWidth: true
        implicitHeight: 46
        radius: theme.radius
        color: theme.well
        Text {
            anchors { left: parent.left; leftMargin: 12; right: actions.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
            text: line.name
            color: theme.text
            elide: Text.ElideRight
            font.family: win.fontFamily
            font.pixelSize: 14
        }
        Row {
            id: actions
            anchors { right: parent.right; rightMargin: 7; verticalCenter: parent.verticalCenter }
            spacing: 6
        }
    }

    ColumnLayout {
        id: column
        width: Math.min(page.width, 860)
        spacing: 6

        Heading { text: qsTr("Presets") }
        Label {
            Layout.fillWidth: true
            text: qsTr("The mouse holds one setup at a time. Keep the others here, and load one when you need it.")
        }
        RowLayout {
            Layout.topMargin: 6
            Layout.bottomMargin: 6
            spacing: 8
            Field {
                id: name
                implicitWidth: 260
                implicitHeight: 34
                placeholder: qsTr("Name for the current setup")
                onAccepted: if (text.trim()) { backend.savePreset(text); text = "" }
            }
            ActionButton {
                text: backend.presets.includes(name.text.trim()) ? qsTr("Replace preset") : qsTr("Save preset")
                enabled: name.text.trim() !== ""
                onClicked: name.accepted()
            }
        }
        Repeater {
            model: backend.presets
            Line {
                required property string modelData
                name: modelData
                ActionButton { implicitHeight: 32; text: qsTr("Load"); onClicked: page.load(parent.parent.name) }
                ActionButton { implicitHeight: 32; text: qsTr("Move to trash"); onClicked: backend.removePreset(parent.parent.name) }
            }
        }
        Line {
            name: qsTr("Factory settings")
            ActionButton {
                implicitHeight: 32
                text: qsTr("Load")
                onClicked: {
                    backend.loadFactory()
                    win.say(qsTr("Loaded the factory settings. Save to put them on the mouse."), false)
                }
            }
        }

        Heading { Layout.topMargin: 24; text: qsTr("Before each save") }
        Label {
            Layout.fillWidth: true
            text: backend.backups.length ? qsTr("What was on the mouse just before you saved over it.")
                                         : qsTr("Every time you save, what was on the mouse is kept here first.")
        }
        Repeater {
            model: backend.backups.slice(0, 10)
            Line {
                required property string modelData
                name: { translator.language; return Date.fromLocaleString(Qt.locale("C"), modelData, "yyyy-MM-dd HH.mm.ss").toLocaleString(Qt.locale(), Locale.ShortFormat) }
                ActionButton {
                    implicitHeight: 32
                    text: qsTr("Load")
                    onClicked: {
                        backend.loadBackup(parent.parent.modelData)
                        win.say(qsTr("Loaded an earlier setup. Save to put it on the mouse."), false)
                    }
                }
            }
        }
    }
}
