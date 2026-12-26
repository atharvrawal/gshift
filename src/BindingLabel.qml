import QtQuick

// What a button does, as keycaps for a shortcut and as words for the rest.
Row {
    id: view
    property var binding: ({})
    property bool shifted: false
    property int size: 14
    property int maxTextWidth: 400
    spacing: 4

    Repeater {
        model: view.binding.caps ?? []
        KeyCap {
            required property string modelData
            text: modelData
            shifted: view.shifted
            size: view.size
        }
    }
    Text {
        visible: text !== ""
        height: Math.round(view.size * 1.9)
        width: Math.min(implicitWidth, view.maxTextWidth)
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        text: view.binding.text ?? ""
        color: view.binding.kind === "off" ? theme.dim : theme.text
        font.family: win.fontFamily
        font.pixelSize: Math.max(12, view.size)
    }
}
