import QtQuick
import QtQuick.Shapes
import "Colors.js" as Colors

// A top-down drawing of the Basilisk V3 Pro 35K, traced from a photo of it:
// the split main buttons, the dark channel with the wheel and the two DPI
// buttons, the diagonal band, the palm rest between its two stripes, the
// textured grips, the side buttons, the multi-function trigger, the logo and
// the underglow strip. Shell
// and trim take their colors from the Omarchy theme.
//
// LED dots take their colors from ledColors (13 entries in matrix order: the
// logo, the scroll wheel, then the underglow left to right), and the buttons
// light up when they are the selected one.
Item {
    id: view
    implicitWidth: 280
    implicitHeight: 430

    property var ledColors: []
    property bool showLeds: true
    property bool ledsInteractive: false
    property var selectedLeds: []
    property bool buttonsInteractive: false
    property string selectedButton: ""
    property string hoveredButton: ""
    // A spectrum or wave to animate (Colors.preview), or null.
    property var cycle: null
    property real clock: 0

    signal ledClicked(int index, var modifiers)
    signal ledHovered(int index)
    signal ledExited()
    signal buttonClicked(string id)

    readonly property int logoLed: 0
    readonly property int wheelLed: 1

    readonly property real s: Math.min(width / 280, height / 430)

    // A white mouse on light themes, a dark one on dark themes, with the
    // black trim of the real thing either way.
    readonly property color shell: theme.dark ? theme.mix(theme.raised, theme.textStrong, 0.12)
                                              : theme.mix(theme.background, "#ffffff", 0.7)
    readonly property color grip: theme.mix(shell, theme.background, 0.3)
    readonly property color trim: theme.dark ? theme.darkest : theme.mix(theme.text, theme.background, 0.12)
    readonly property color outline: theme.dark ? theme.borderStrong : theme.mix(theme.borderStrong, theme.text, 0.3)
    readonly property color part: theme.mix(trim, theme.dark ? theme.textStrong : "#ffffff", 0.18)

    function ledColor(i) {
        if (cycle)
            return Colors.cycleColor(cycle, i, clock)
        return ledColors.length > i ? ledColors[i] : theme.raised
    }

    function buttonFill(id, base) {
        return selectedButton === id ? theme.mix(base, theme.accent, 0.5)
             : hoveredButton === id ? theme.mix(base, theme.accent, 0.22) : base
    }

    NumberAnimation on clock {
        running: view.cycle !== null && view.visible
        from: 0; to: 3600; duration: 3600000; loops: Animation.Infinite
    }

    // The underglow strip, just outside the base: from the thumb side around
    // the back to the right side, evenly spaced along the outline.
    readonly property var underglow: [
        Qt.point(5, 194), Qt.point(1, 254), Qt.point(15, 311), Qt.point(53, 355),
        Qt.point(90, 393), Qt.point(148, 404), Qt.point(203, 383), Qt.point(237, 335),
        Qt.point(252, 277), Qt.point(254, 218), Qt.point(252, 158),
    ]

    Item {
        width: 280; height: 430
        anchors.centerIn: parent
        scale: view.s

        // Everything below is in the coordinates of the traced photo.
        Item {
            x: 12; y: 12
            width: 256; height: 406

            // Underglow glow under the body.
            Repeater {
                model: view.showLeds ? 11 : 0
                delegate: Shape {
                    id: halo
                    required property int index
                    readonly property point p: view.underglow[index]
                    readonly property color c: view.ledColor(index + 2)
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: "transparent"
                        fillGradient: RadialGradient {
                            centerX: halo.p.x; centerY: halo.p.y; centerRadius: 36
                            focalX: halo.p.x; focalY: halo.p.y
                            GradientStop { position: 0; color: Qt.alpha(halo.c, 0.5) }
                            GradientStop { position: 1; color: Qt.alpha(halo.c, 0) }
                        }
                        PathAngleArc { centerX: halo.p.x; centerY: halo.p.y; radiusX: 36; radiusY: 36; startAngle: 0; sweepAngle: 360 }
                    }
                }
            }

            // The base and the black trim that shows between the panels.
            Shape {
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: view.outline
                    strokeWidth: 1.5
                    fillColor: view.trim
                    PathSvg { path: "M60,58 L118,10 Q122,7 127,8 L130,22 L160,22 L162,8 Q167,7 172,10 L228,40 Q235,46 236,60 L237,126 L240,165 Q242,215 240,265 Q236,305 222,336 Q200,390 140,391 Q85,390 62,346 Q40,326 24,300 Q12,275 14,240 Q15,200 22,180 Q30,160 48,152 L48,140 Q48,95 55,70 Z" }
                }
                // Textured grips on both sides.
                ShapePath {
                    strokeColor: "transparent"
                    fillColor: view.grip
                    PathSvg { path: "M48,152 L49,232 Q55,247 68,250 Q73,280 74,300 Q73,325 62,343 Q40,326 24,300 Q12,275 14,240 Q15,200 22,180 Q30,160 48,152 Z" }
                }
                ShapePath {
                    strokeColor: "transparent"
                    fillColor: view.grip
                    PathSvg { path: "M237,132 L240,165 Q242,215 240,265 Q236,305 222,336 Q216,320 214,295 Q212,250 216,205 Q218,170 223,148 Z" }
                }
                // Palm rest, between the band and the two stripes.
                ShapePath {
                    strokeColor: "transparent"
                    fillColor: view.shell
                    PathSvg { path: "M78,246 L210,172 Q204,215 200,250 Q197,290 203,315 Q208,335 216,345 Q196,388 140,390 Q92,389 71,350 Q79,335 81,315 Q84,290 79,262 Z" }
                }
            }

            // Main buttons, shaped like the real ones so the click lands
            // where the drawing says.
            Repeater {
                model: [
                    { id: "BTN_LEFT", path: "M60,58 L118,10 Q122,7 127,8 L128,192 L66,229 Q58,236 55,228 Q50,200 49,150 Q48,100 55,70 Z" },
                    { id: "BTN_RIGHT", path: "M162,8 Q167,7 172,10 L228,40 Q235,46 236,60 L236,127 L161,172 Z" },
                ]
                delegate: Shape {
                    id: mainButton
                    required property var modelData
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer
                    containsMode: Shape.FillContains
                    ShapePath {
                        strokeColor: "transparent"
                        fillColor: view.buttonFill(mainButton.modelData.id, view.shell)
                        Behavior on fillColor { ColorAnimation { duration: 120 } }
                        PathSvg { path: mainButton.modelData.path }
                    }
                    MouseArea {
                        anchors.fill: parent
                        containmentMask: mainButton
                        enabled: view.buttonsInteractive
                        hoverEnabled: true
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onEntered: view.hoveredButton = mainButton.modelData.id
                        onExited: if (view.hoveredButton === mainButton.modelData.id) view.hoveredButton = ""
                        onClicked: view.buttonClicked(mainButton.modelData.id)
                    }
                }
            }

            // Wheel tilt marks printed beside the wheel.
            Text { x: 116; y: 88; text: "‹"; color: view.outline; font.pixelSize: 14 }
            Text { x: 168; y: 88; text: "›"; color: view.outline; font.pixelSize: 14 }

            // Scroll wheel, with its LED as the two strips beside it.
            Item {
                id: wheel
                x: 131; y: 64; width: 28; height: 70
                readonly property bool chosen: view.selectedButton === "BTN_MIDDLE" || view.selectedButton.indexOf("WHEEL") === 0
                                               || view.selectedButton.indexOf("TILT") === 0
                Repeater {
                    model: view.showLeds ? [1, 24] : []
                    delegate: Rectangle {
                        required property int modelData
                        x: modelData; y: 2; width: 3; height: 66; radius: 1.5
                        color: view.ledColor(view.wheelLed)
                    }
                }
                Rectangle {
                    x: 6; y: 1; width: 16; height: 68; radius: 4
                    color: theme.mix(view.trim, theme.textStrong, 0.08)
                    border.color: wheel.chosen ? theme.accent : view.hoveredButton === "BTN_MIDDLE" ? theme.mix(view.part, theme.accent, 0.6) : view.part
                    border.width: wheel.chosen ? 2 : 1
                    // Ribs.
                    Column {
                        anchors.centerIn: parent
                        spacing: 4
                        Repeater {
                            model: 11
                            delegate: Rectangle { width: 10; height: 1.5; color: view.part }
                        }
                    }
                }
                Rectangle {
                    visible: view.showLeds && view.selectedLeds.indexOf(view.wheelLed) >= 0
                    anchors.fill: parent; anchors.margins: -4
                    radius: 8; color: "transparent"; border.color: theme.textStrong; border.width: 2
                }
                MouseArea {
                    anchors.fill: parent; anchors.margins: -4
                    enabled: view.ledsInteractive || view.buttonsInteractive
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onEntered: view.ledsInteractive ? view.ledHovered(view.wheelLed) : view.hoveredButton = "BTN_MIDDLE"
                    onExited: view.ledsInteractive ? view.ledExited() : view.hoveredButton = ""
                    onClicked: mouse => view.ledsInteractive ? view.ledClicked(view.wheelLed, mouse.modifiers) : view.buttonClicked("BTN_MIDDLE")
                }
            }

            // The scroll-mode and DPI buttons behind the wheel. The mouse
            // handles them itself unless OmaRazer takes them over.
            Repeater {
                model: [
                    { id: "SCROLL_MODE_BUTTON", y: 141 },
                    { id: "DPI_BUTTON", y: 165 },
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: 136; y: modelData.y; width: 18; height: 19; radius: 3
                    color: view.selectedButton === modelData.id ? theme.accent : view.buttonFill(modelData.id, view.part)
                    border.color: theme.mix(view.part, theme.textStrong, 0.15)
                    MouseArea {
                        anchors.fill: parent; anchors.margins: -2
                        enabled: view.buttonsInteractive
                        hoverEnabled: true
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onEntered: view.hoveredButton = parent.modelData.id
                        onExited: if (view.hoveredButton === parent.modelData.id) view.hoveredButton = ""
                        onClicked: view.buttonClicked(parent.modelData.id)
                    }
                }
            }

            // Side buttons on the thumb side: forward (front) and back (rear).
            Repeater {
                model: [
                    { id: "BTN_EXTRA", y: 172, h: 30 },
                    { id: "BTN_SIDE", y: 208, h: 32 },
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: 40; y: modelData.y; width: 13; height: modelData.h; radius: 5
                    color: view.selectedButton === modelData.id ? theme.accent : view.buttonFill(modelData.id, view.shell)
                    border.color: view.outline
                    MouseArea {
                        anchors.fill: parent; anchors.margins: -5
                        enabled: view.buttonsInteractive
                        hoverEnabled: true
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onEntered: view.hoveredButton = parent.modelData.id
                        onExited: if (view.hoveredButton === parent.modelData.id) view.hoveredButton = ""
                        onClicked: view.buttonClicked(parent.modelData.id)
                    }
                }
            }
            // The multi-function trigger, at the front of the thumb grip below
            // the side buttons.
            Rectangle {
                readonly property string buttonId: "MULTI_TRIGGER"
                x: 20; y: 158; width: 11; height: 24; radius: 4
                rotation: 38
                color: view.selectedButton === buttonId ? theme.accent : view.buttonFill(buttonId, view.part)
                border.color: view.outline
                MouseArea {
                    anchors.fill: parent; anchors.margins: -6
                    enabled: view.buttonsInteractive
                    hoverEnabled: true
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onEntered: view.hoveredButton = parent.buttonId
                    onExited: if (view.hoveredButton === parent.buttonId) view.hoveredButton = ""
                    onClicked: view.buttonClicked(parent.buttonId)
                }
            }

            // Logo (LED 0)
            Item {
                x: 120; y: 296; width: 44; height: 44
                Rectangle {
                    anchors.centerIn: parent
                    width: 36; height: 36; radius: 18
                    color: "transparent"
                    border.color: view.showLeds ? view.ledColor(view.logoLed) : view.outline
                    border.width: 4
                    Rectangle {
                        anchors.centerIn: parent
                        width: 12; height: 12; radius: 6
                        color: view.showLeds ? view.ledColor(view.logoLed) : view.outline
                    }
                }
                Rectangle {
                    visible: view.showLeds && view.selectedLeds.indexOf(view.logoLed) >= 0
                    anchors.fill: parent; anchors.margins: -3
                    radius: width / 2; color: "transparent"; border.color: theme.textStrong; border.width: 2
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: view.ledsInteractive
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onEntered: view.ledHovered(view.logoLed)
                    onExited: view.ledExited()
                    onClicked: mouse => view.ledClicked(view.logoLed, mouse.modifiers)
                }
            }

            // Underglow LEDs (2-12)
            Repeater {
                model: view.showLeds ? 11 : 0
                delegate: Rectangle {
                    required property int index
                    readonly property point p: view.underglow[index]
                    readonly property bool chosen: view.selectedLeds.indexOf(index + 2) >= 0
                    x: p.x - 8; y: p.y - 8
                    width: 16; height: 16; radius: 8
                    color: view.ledColor(index + 2)
                    border.color: chosen ? theme.textStrong : Qt.darker(color, 1.6)
                    border.width: chosen ? 3 : 1
                    MouseArea {
                        anchors.fill: parent; anchors.margins: -5
                        enabled: view.ledsInteractive
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: view.ledHovered(parent.index + 2)
                        onExited: view.ledExited()
                        onClicked: mouse => view.ledClicked(parent.index + 2, mouse.modifiers)
                    }
                }
            }
        }
    }
}
