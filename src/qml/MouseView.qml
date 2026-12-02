import QtQuick
import QtQuick.Shapes

// A top-down drawing of the Basilisk V3 Pro 35K: buttons, wheel, logo and the
// underglow strip. LED dots take their colors from ledColors (13 entries in
// matrix order: wheel, logo, then the underglow left to right), and the
// buttons light up when they are the selected one.
Item {
    id: view
    implicitWidth: 260
    implicitHeight: 430

    property var ledColors: []
    property bool showLeds: true
    property bool ledsInteractive: false
    property var selectedLeds: []
    property bool buttonsInteractive: false
    property string selectedButton: ""
    property string hoveredButton: ""
    property bool rainbow: false
    property real rainbowPhase: 0

    signal ledClicked(int index, var modifiers)
    signal ledHovered(int index)
    signal ledExited()
    signal buttonClicked(string id)

    readonly property real s: Math.min(width / 260, height / 430)

    function ledColor(i) {
        if (rainbow)
            return Qt.hsva(((i / 13) + rainbowPhase) % 1, 1, 1, 1)
        return ledColors.length > i ? ledColors[i] : "#222226"
    }

    NumberAnimation on rainbowPhase {
        running: view.rainbow && view.visible
        from: 0; to: 1; duration: 4000; loops: Animation.Infinite
    }

    // The underglow dots sit just outside the lower body, from the thumb
    // side around the back to the right side.
    function underglowPoint(n) {
        const t = (200 - n * 22) * Math.PI / 180
        return Qt.point(130 + 112 * Math.cos(t), 300 + 116 * Math.sin(t))
    }

    Item {
        width: 260; height: 430
        anchors.centerIn: parent
        scale: view.s

        // Underglow halo under the body.
        Repeater {
            model: view.showLeds ? 11 : 0
            delegate: Rectangle {
                required property int index
                readonly property point p: view.underglowPoint(index)
                x: p.x - 26; y: p.y - 26
                width: 52; height: 52; radius: 26
                color: view.ledColor(index + 2)
                opacity: 0.22
            }
        }

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            // Body
            ShapePath {
                strokeColor: "#3a3a42"
                strokeWidth: 2
                fillGradient: LinearGradient {
                    x1: 0; y1: 0; x2: 0; y2: 430
                    GradientStop { position: 0; color: "#24242a" }
                    GradientStop { position: 1; color: "#18181c" }
                }
                startX: 130; startY: 18
                PathCubic { x: 232; y: 170; control1X: 200; control1Y: 18; control2X: 232; control2Y: 90 }
                PathCubic { x: 130; y: 412; control1X: 238; control1Y: 300; control2X: 210; control2Y: 412 }
                PathCubic { x: 26; y: 250; control1X: 60; control1Y: 412; control2X: 30; control2Y: 330 }
                PathCubic { x: 44; y: 150; control1X: 18; control1Y: 205; control2X: 40; control2Y: 185 }
                PathCubic { x: 130; y: 18; control1X: 50; control1Y: 80; control2X: 70; control2Y: 18 }
            }
            // Split between the main buttons, and the edge of the palm rest.
            ShapePath {
                strokeColor: "#3a3a42"
                strokeWidth: 2
                fillColor: "transparent"
                startX: 130; startY: 18
                PathLine { x: 130; y: 168 }
            }
            ShapePath {
                strokeColor: "#3a3a42"
                strokeWidth: 2
                fillColor: "transparent"
                startX: 47; startY: 160
                PathQuad { x: 230; y: 168; controlX: 135; controlY: 196 }
            }
        }

        // Main buttons (hotspots)
        Repeater {
            model: [
                { id: "BTN_LEFT", x: 52, y: 30, w: 74, h: 130 },
                { id: "BTN_RIGHT", x: 134, y: 30, w: 92, h: 130 },
            ]
            delegate: Rectangle {
                required property var modelData
                x: modelData.x; y: modelData.y; width: modelData.w; height: modelData.h
                radius: 30
                color: theme.accent
                opacity: view.selectedButton === modelData.id ? 0.35 : view.hoveredButton === modelData.id ? 0.15 : 0
                Behavior on opacity { NumberAnimation { duration: 120 } }
                MouseArea {
                    anchors.fill: parent
                    enabled: view.buttonsInteractive
                    hoverEnabled: true
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onEntered: view.hoveredButton = parent.modelData.id
                    onExited: if (view.hoveredButton === parent.modelData.id) view.hoveredButton = ""
                    onClicked: view.buttonClicked(parent.modelData.id)
                }
            }
        }

        // Scroll wheel (LED 0)
        Rectangle {
            id: wheel
            x: 119; y: 52; width: 22; height: 56; radius: 11
            color: "#101013"
            border.color: (view.selectedButton === "BTN_MIDDLE" || view.selectedButton.indexOf("WHEEL") === 0
                           || view.selectedButton.indexOf("TILT") === 0) ? theme.accent : "#4a4a52"
            border.width: 2
            Rectangle {
                visible: view.showLeds
                anchors.centerIn: parent
                width: 8; height: 40; radius: 4
                color: view.ledColor(0)
                opacity: 0.95
            }
            Rectangle {
                visible: view.showLeds && view.selectedLeds.indexOf(0) >= 0
                anchors.fill: parent; anchors.margins: -5
                radius: 15; color: "transparent"; border.color: "white"; border.width: 2
            }
            MouseArea {
                anchors.fill: parent; anchors.margins: -4
                enabled: view.ledsInteractive || view.buttonsInteractive
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onEntered: view.ledsInteractive ? view.ledHovered(0) : view.hoveredButton = "BTN_MIDDLE"
                onExited: view.ledsInteractive ? view.ledExited() : view.hoveredButton = ""
                onClicked: mouse => view.ledsInteractive ? view.ledClicked(0, mouse.modifiers) : view.buttonClicked("BTN_MIDDLE")
            }
        }

        // DPI and scroll-mode buttons behind the wheel (handled by the mouse
        // itself), drawn for reference.
        Rectangle { x: 124; y: 122; width: 12; height: 18; radius: 4; color: "#2c2c33"; border.color: "#44444c" }

        // Side buttons on the thumb side: forward (front) and back (rear).
        Repeater {
            model: [
                { id: "BTN_EXTRA", y: 168 },
                { id: "BTN_SIDE", y: 214 },
            ]
            delegate: Rectangle {
                required property var modelData
                x: 22; y: modelData.y; width: 16; height: 40; radius: 6
                color: view.selectedButton === modelData.id ? theme.accent
                     : view.hoveredButton === modelData.id ? Qt.lighter("#2c2c33", 1.6) : "#2c2c33"
                border.color: "#4a4a52"
                MouseArea {
                    anchors.fill: parent; anchors.margins: -6
                    enabled: view.buttonsInteractive
                    hoverEnabled: true
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onEntered: view.hoveredButton = parent.modelData.id
                    onExited: if (view.hoveredButton === parent.modelData.id) view.hoveredButton = ""
                    onClicked: view.buttonClicked(parent.modelData.id)
                }
            }
        }
        // Sensitivity clutch, under the side buttons.
        Rectangle { x: 16; y: 262; width: 12; height: 22; radius: 4; color: "#2c2c33"; border.color: "#44444c" }

        // Logo (LED 1)
        Item {
            x: 106; y: 292; width: 48; height: 48
            Rectangle {
                anchors.centerIn: parent
                width: 40; height: 40; radius: 20
                color: "transparent"
                border.color: view.showLeds ? view.ledColor(1) : "#3a3a42"
                border.width: 4
                Rectangle {
                    anchors.centerIn: parent
                    width: 14; height: 14; radius: 7
                    color: view.showLeds ? view.ledColor(1) : "#3a3a42"
                }
            }
            Rectangle {
                visible: view.showLeds && view.selectedLeds.indexOf(1) >= 0
                anchors.fill: parent; anchors.margins: -3
                radius: width / 2; color: "transparent"; border.color: "white"; border.width: 2
            }
            MouseArea {
                anchors.fill: parent
                enabled: view.ledsInteractive
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onEntered: view.ledHovered(1)
                onExited: view.ledExited()
                onClicked: mouse => view.ledClicked(1, mouse.modifiers)
            }
        }

        // Underglow LEDs (2-12)
        Repeater {
            model: view.showLeds ? 11 : 0
            delegate: Rectangle {
                required property int index
                readonly property point p: view.underglowPoint(index)
                readonly property bool chosen: view.selectedLeds.indexOf(index + 2) >= 0
                x: p.x - 8; y: p.y - 8
                width: 16; height: 16; radius: 8
                color: view.ledColor(index + 2)
                border.color: chosen ? "white" : Qt.darker(color, 1.6)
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
