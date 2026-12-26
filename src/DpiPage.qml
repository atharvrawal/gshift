import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Pointer speed: up to five levels, polling rate, and the lights by the thumb.
Flickable {
    id: page
    contentHeight: column.height
    clip: true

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

    ColumnLayout {
        id: column
        width: Math.min(page.width, 860)
        spacing: 8

        Heading { text: qsTr("DPI levels") }
        Label {
            Layout.fillWidth: true
            text: qsTr("DPI up and DPI down move through these. The mouse starts on the default, and DPI shift uses the shift level while held.")
        }
        Repeater {
            model: backend.dpi.length
            RowLayout {
                id: level
                required property int index
                readonly property int value: backend.dpi[index] ?? 0
                Layout.fillWidth: true
                Layout.topMargin: 4
                spacing: 12

                Slider {
                    id: slider
                    Layout.fillWidth: true
                    from: backend.dpiMin
                    to: backend.dpiMax
                    stepSize: backend.dpiStep
                    snapMode: Slider.SnapAlways
                    value: level.value
                    onPressedChanged: if (!pressed) backend.setDpi(level.index, value)
                    Keys.onReleased: backend.setDpi(level.index, value)
                    Accessible.name: qsTr("DPI level %1").arg(level.index + 1)
                    background: Rectangle {
                        x: slider.leftPadding
                        y: slider.topPadding + slider.availableHeight / 2 - 3
                        width: slider.availableWidth
                        height: 6
                        radius: Math.min(3, theme.radius)
                        color: theme.raised
                        Rectangle { width: slider.visualPosition * parent.width; height: 6; radius: parent.radius; color: theme.dim }
                    }
                    handle: Rectangle {
                        x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                        y: slider.topPadding + slider.availableHeight / 2 - height / 2
                        width: 12; height: 24
                        radius: Math.min(4, theme.radius)
                        color: theme.text
                        border.width: slider.activeFocus ? 2 : 0
                        border.color: theme.warning
                    }
                }
                Field {
                    id: number
                    implicitWidth: 76
                    validator: IntValidator { bottom: 1; top: 99999 }
                    Accessible.name: qsTr("DPI level %1").arg(level.index + 1)
                    function show() { text = slider.pressed ? Math.round(slider.value) : level.value }
                    function apply() { if (acceptableInput) backend.setDpi(level.index, parseInt(text)); show() }
                    Component.onCompleted: show()
                    onAccepted: apply()
                    onFinished: apply()
                    Connections {
                        target: slider
                        function onValueChanged() { number.show() }
                    }
                }
                ActionButton {
                    implicitHeight: 32
                    text: qsTr("Default")
                    on: backend.defaultDpi === level.index
                    onClicked: backend.setDefaultDpi(level.index)
                }
                ActionButton {
                    implicitHeight: 32
                    text: qsTr("Shift")
                    on: backend.shiftDpi === level.index
                    onClicked: backend.setShiftDpi(level.index)
                }
                ActionButton {
                    implicitHeight: 32
                    text: qsTr("Remove")
                    enabled: backend.dpi.length > 1
                    onClicked: backend.removeDpi(level.index)
                }
            }
        }
        RowLayout {
            Layout.topMargin: 6
            spacing: 12
            ActionButton {
                text: qsTr("Add level")
                enabled: backend.dpi.length < 5
                onClicked: backend.addDpi()
            }
            Label { text: qsTr("Up to five, from %1 to %2 in steps of %3.").arg(backend.dpiMin).arg(backend.dpiMax).arg(backend.dpiStep) }
        }

        Heading { Layout.topMargin: 24; text: qsTr("Polling rate") }
        Label { Layout.fillWidth: true; text: qsTr("How many times a second the mouse reports to the computer. 1000 is the smoothest.") }
        Segmented {
            Layout.topMargin: 4
            options: [125, 250, 500, 1000].map(hz => ({ value: hz, text: qsTr("%1 Hz").arg(hz) }))
            current: backend.pollingHz
            onPicked: value => backend.setPollingHz(value)
        }

        Heading { Layout.topMargin: 24; text: qsTr("DPI lights") }
        Label { Layout.fillWidth: true; text: qsTr("The three small lights next to your thumb.") }
        Segmented {
            Layout.topMargin: 4
            options: [{ value: 4, text: qsTr("After a change") }, { value: 2, text: qsTr("Always on") }, { value: 1, text: qsTr("Off") }]
            current: backend.dpiLights
            onPicked: value => backend.setDpiLights(value)
        }
    }
}
