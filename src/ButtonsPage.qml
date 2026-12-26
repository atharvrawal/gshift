import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// Both layers side by side, the mouse they belong to, and the editor for the
// chosen cell.
Item {
    id: page
    property int selected: 4        // Forward, the button most people start with
    property bool shifted: false
    readonly property var button: backend.buttons[selected] ?? ({})
    readonly property bool onGshift: button.normal?.gshift ?? false
    // Thumb buttons from front to back, as they lie on the mouse, then the
    // three nobody wants to change by accident.
    readonly property var order: [7, 6, 5, 4, 3, 0, 1, 2]

    function pick(button, shift) {
        selected = button
        shifted = shift && !(backend.buttons[button]?.normal.gshift ?? false)
    }
    function step(rows) {
        const at = order.indexOf(selected)
        pick(order[Math.max(0, Math.min(order.length - 1, at + rows))], shifted)
    }
    function record() { editor.startRecording() }

    Connections {
        target: backend
        // Pressing a button on the mouse opens it here, in the layer the mouse
        // is in. The main buttons are busy operating the window, and G-shift is
        // only being held to reach another one.
        function onButtonPressed(button, shift) {
            if (button >= 3 && win.active && !win.recording && !(backend.buttons[button].normal.gshift && !shift))
                page.pick(button, shift)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        RowLayout {
            id: top
            Layout.fillWidth: true
            // The table and the mouse get what the editor doesn't need, up to
            // a comfortable size. On a tall window the rest is left at the end.
            readonly property real editorHeight: 92 + Math.min(page.width / 22.5, 56) * 7.25
            Layout.fillHeight: false
            Layout.preferredHeight: Math.max((page.height - 29) * .5, Math.min(page.height - 29 - editorHeight, 505))
            spacing: 26

            ColumnLayout {
                id: table
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 3

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: false
                    Layout.preferredHeight: 26
                    spacing: 6
                    Item { Layout.preferredWidth: 128 }
                    Text {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        leftPadding: 10
                        text: qsTr("Pressed on its own")
                        color: backend.gshiftHeld ? theme.dim : theme.text
                        font.family: win.fontFamily
                        font.pixelSize: 13
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.fillHeight: true
                        radius: theme.radius
                        color: backend.gshiftHeld ? theme.accent : "transparent"
                        Text {
                            anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
                            text: qsTr("Pressed with G-shift held")
                            color: backend.gshiftHeld ? theme.accentForeground : theme.text
                            font.family: win.fontFamily
                            font.pixelSize: 13
                        }
                    }
                }

                Repeater {
                    id: rows
                    model: page.order
                    RowLayout {
                        id: row
                        required property int modelData
                        readonly property var entry: backend.buttons[modelData] ?? ({})
                        readonly property bool gshift: entry.normal?.gshift ?? false
                        readonly property bool down: backend.pressedMask >> modelData & 1
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.maximumHeight: 52
                        spacing: 6

                        Text {
                            Layout.preferredWidth: 128
                            text: row.entry.name ?? ""
                            color: page.selected === row.modelData || drawing.hovered === row.modelData ? theme.text : theme.dim
                            elide: Text.ElideRight
                            font.family: win.fontFamily
                            font.pixelSize: 14
                            font.weight: (page.selected === row.modelData) ? Font.DemiBold : Font.Normal
                        }
                        BindingCell {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            visible: !row.gshift
                            binding: row.entry.normal ?? ({})
                            opacity: row.entry.locked ? .6 : 1
                            selected: page.selected === row.modelData && !page.shifted
                            changed: row.entry.normalChanged ?? false
                            live: row.down && !backend.gshiftHeld
                            onPicked: page.pick(row.modelData, false)
                        }
                        BindingCell {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            visible: !row.gshift
                            binding: row.entry.shift ?? ({})
                            shifted: true
                            opacity: row.entry.locked || !backend.hasGshift ? .6 : 1
                            selected: page.selected === row.modelData && page.shifted
                            changed: row.entry.shiftChanged ?? false
                            live: row.down && backend.gshiftHeld
                            onPicked: page.pick(row.modelData, true)
                        }
                        Rectangle {
                            // The G-shift button is the hinge between the two
                            // layers, so it spans both.
                            visible: row.gshift
                            Layout.fillWidth: true
                            Layout.preferredWidth: 2
                            Layout.fillHeight: true
                            radius: theme.radius
                            color: row.down ? theme.accent : theme.well
                            border.width: page.selected === row.modelData ? 2 : 1
                            border.color: theme.accent
                            Text {
                                anchors { left: parent.left; right: parent.right; margins: 10; verticalCenter: parent.verticalCenter }
                                text: row.down ? qsTr("G-shift is on") : qsTr("G-shift. Hold it to use the right column.")
                                color: row.down ? theme.accentForeground : theme.text
                                elide: Text.ElideRight
                                font.family: win.fontFamily
                                font.pixelSize: 13
                            }
                            TapHandler { onTapped: page.pick(row.modelData, false) }
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                        }
                    }
                }
                Item { Layout.fillHeight: true; Layout.preferredHeight: 0 }
                RowLayout {
                    visible: backend.status === "ready" && (!backend.hasGshift || backend.clicksLost)
                    Layout.fillWidth: true
                    Layout.fillHeight: false
                    spacing: 12
                    Text {
                        Layout.fillWidth: true
                        text: backend.hasGshift ? qsTr("Clicks set to Nothing on the right stop working while G-shift is held.")
                                                : qsTr("No button is G-shift, so the right column can’t be reached.")
                        color: theme.warning
                        wrapMode: Text.Wrap
                        font.family: win.fontFamily
                        font.pixelSize: 13
                    }
                    ActionButton {
                        implicitHeight: 32
                        text: backend.hasGshift ? qsTr("Keep clicks working") : qsTr("Make Sniper the G-shift button")
                        onClicked: backend.hasGshift ? backend.keepClicks() : backend.setBinding(5, false, "gshift")
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: false
                Layout.preferredWidth: Math.max(170, Math.min(300, page.width * .24))
                Layout.fillHeight: true
                spacing: 6
                MouseDrawing {
                    id: drawing
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    selected: page.selected
                    shifted: page.shifted || page.onGshift
                    onPicked: button => page.pick(button, page.shifted)
                }
                Row {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 8
                    Text {
                        height: 25
                        verticalAlignment: Text.AlignVCenter
                        text: backend.lastSent.spec ? qsTr("Just sent") : qsTr("Press a button to try it")
                        color: theme.dim
                        font.family: win.fontFamily
                        font.pixelSize: 13
                    }
                    BindingLabel { visible: backend.lastSent.spec !== undefined; binding: backend.lastSent; size: 13; maxTextWidth: 150 }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: theme.line
        }

        EditorPanel {
            id: editor
            Layout.fillWidth: true
            Layout.fillHeight: true
            button: page.button
            shifted: page.shifted
        }
    }

    Shape {
        // From the chosen row to its button on the mouse.
        id: leader
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        readonly property var row: rows.count ? rows.itemAt(page.order.indexOf(page.selected)) : null
        readonly property point from: {
            page.width; page.height; row?.y; row?.height; table.width
            return row ? row.mapToItem(page, row.width, row.height / 2) : Qt.point(0, 0)
        }
        readonly property point to: {
            page.width; page.height; drawing.width; drawing.height; drawing.x
            const p = drawing.anchor(page.selected)
            return drawing.mapToItem(page, p.x, p.y)
        }
        ShapePath {
            strokeColor: page.shifted || page.onGshift ? theme.accent : theme.text
            strokeWidth: 1.5
            fillColor: "transparent"
            startX: leader.from.x + 4; startY: leader.from.y
            PathLine { x: leader.from.x + 20; y: leader.from.y }
            PathLine { x: leader.to.x; y: leader.to.y }
        }
        ShapePath {
            strokeColor: "transparent"
            fillColor: page.shifted || page.onGshift ? theme.accent : theme.text
            PathAngleArc { centerX: leader.to.x; centerY: leader.to.y; radiusX: 4; radiusY: 4; startAngle: 0; sweepAngle: 360 }
        }
    }
}
