import QtQuick
import QtQuick.Shapes

// The G402 from above. Every button is a shape of its own, so it can be
// pointed at, picked, and lit up while it is physically held down.
Item {
    id: drawing
    property int selected: -1
    property int hovered: -1
    property bool shifted: false
    signal picked(int button)

    readonly property real unit: Math.min(width / 400, height / 890)
    // Where a line to the button should end, in this item's coordinates.
    function anchor(button) {
        const points = [[200, 190], [330, 200], [318, 300], [180, 556], [160, 455], [98, 395], [176, 340], [160, 245]]
        const point = points[button] ?? points[0]
        return Qt.point(art.x + (point[0] - 26) * unit, art.y + (point[1] - 20) * unit)
    }

    Item {
        id: art
        width: 390 * drawing.unit
        height: 880 * drawing.unit
        anchors.centerIn: parent

        Item {
            // The paths below are drawn on a 460 by 1000 sheet.
            transform: [Translate { x: -26; y: -20 }, Scale { xScale: drawing.unit; yScale: drawing.unit }]

            Shape {
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: "transparent"
                    fillColor: theme.line
                    PathSvg { path: "M206 24 H223 V72 H228 V130 H200 V72 H206 Z" }
                }
                ShapePath {
                    strokeColor: theme.line
                    strokeWidth: 3
                    fillColor: theme.raised
                    joinStyle: ShapePath.RoundJoin
                    PathSvg {
                        path: "M222 118 C195 135 170 155 156 185 L143 212 L74 294 C66 320 52 440 34 560 C28 620 36 640 58 662 L122 716 C134 728 136 740 133 760 C126 790 120 815 124 835 C132 868 165 890 204 896 C240 898 262 880 290 850 C350 785 395 690 408 560 C412 480 408 420 390 330 C372 240 345 175 310 135 C290 113 270 100 258 97 C248 96 240 106 244 116 L240 128 Z"
                    }
                }
                ShapePath {
                    strokeColor: theme.line
                    strokeWidth: 3
                    fillColor: "transparent"
                    PathSvg { path: "M196 612 C192 640 196 650 210 660 L294 730 C303 738 303 748 298 762 C278 815 240 865 202 895 M320 474 C290 495 250 512 230 520 C222 524 219 532 220 545 L222 630 C224 645 230 655 240 662 L322 728 C330 736 330 745 325 760 C305 815 270 865 232 893" }
                }
                ShapePath {
                    // The three DPI lights.
                    strokeColor: "transparent"
                    fillColor: theme.dim
                    PathSvg { path: "M113 313 L134 303 L133 311 L115 320 Z M117 337 L138 327 L137 335 L119 344 Z M121 361 L142 351 L141 359 L123 368 Z" }
                }
            }

            Repeater {
                model: [
                    "M222 118 C195 135 170 155 158 184 L206 374 L170 391 L192 511 C240 496 285 465 320 433 C312 380 290 290 262 205 C250 168 238 142 228 120 Z",
                    "M244 116 C240 104 250 95 260 97 C285 105 310 130 335 170 C370 235 392 330 408 470 C409 490 409 505 408 520 C396 480 375 448 356 433 C352 380 340 320 316 250 C300 205 275 155 244 116 Z",
                    "M280 240 C300 236 320 245 332 268 C342 290 340 330 330 360 L318 360 C300 330 288 280 280 240 Z",
                    "M164 518 L185 501 C192 540 196 580 195 610 C190 616 184 612 181 600 C172 570 167 540 164 518 Z",
                    "M141 412 L149 396 L166 392 L185 495 L162 512 Z",
                    "M84 345 C84 338 92 328 99 328 C103 328 104 332 104 340 L118 436 L97 455 C90 457 80 455 81 445 Z",
                    "M151 302 L184 291 L203 373 L164 388 Z",
                    "M157 188 C145 205 140 220 142 232 L150 298 L183 287 Z"
                ]
                Shape {
                    id: part
                    required property int index
                    required property string modelData
                    readonly property bool down: backend.pressedMask >> index & 1
                    readonly property bool chosen: drawing.selected === index
                    // The accent always means G-shift, here as everywhere.
                    readonly property color ink: drawing.shifted || backend.gshiftHeld ? theme.accent : theme.text
                    width: 460; height: 1000
                    preferredRendererType: Shape.CurveRenderer
                    containsMode: Shape.FillContains
                    ShapePath {
                        strokeColor: part.down || part.chosen ? part.ink : drawing.hovered === part.index ? theme.dim : theme.line
                        strokeWidth: part.chosen ? 5 : 3
                        joinStyle: ShapePath.RoundJoin
                        fillColor: part.down ? part.ink : theme.background
                        PathSvg { path: part.modelData }
                    }
                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                        onHoveredChanged: drawing.hovered = hovered ? part.index : drawing.hovered === part.index ? -1 : drawing.hovered
                    }
                    TapHandler { onTapped: drawing.picked(part.index) }
                }
            }
        }
    }
}
