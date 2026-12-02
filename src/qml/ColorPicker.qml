import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Hue strip, saturation/value square, hex field and swatches. Emits picked()
// with a "#rrggbb" string while dragging and on every other change.
ColumnLayout {
    id: picker
    property color color: "#44d17a"
    signal picked(string color)
    spacing: 10

    property real hue: 0
    property real sat: 1
    property real val: 1
    property bool _internal: false

    function sync() {
        if (_internal)
            return
        if (color.hsvHue >= 0)
            hue = color.hsvHue
        sat = color.hsvSaturation
        val = color.hsvValue
        hex.text = color.toString().substring(1)
    }
    onColorChanged: sync()
    Component.onCompleted: sync()

    function emitHsv() {
        const c = Qt.hsva(hue, sat, val, 1)
        _internal = true
        hex.text = c.toString().substring(1)
        picked(c.toString())
        _internal = false
    }

    Rectangle {
        id: square
        Layout.fillWidth: true
        Layout.preferredHeight: 150
        radius: Math.min(4, theme.radius)
        clip: true
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "white" }
            GradientStop { position: 1; color: Qt.hsva(picker.hue, 1, 1, 1) }
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 1; color: "black" }
            }
        }
        Rectangle {
            width: 14; height: 14; radius: 7
            color: "transparent"
            border.color: picker.val > 0.5 ? "black" : "white"
            border.width: 2
            x: picker.sat * square.width - 7
            y: (1 - picker.val) * square.height - 7
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            function pick(mouse) {
                picker.sat = Math.max(0, Math.min(1, mouse.x / width))
                picker.val = Math.max(0, Math.min(1, 1 - mouse.y / height))
                picker.emitHsv()
            }
            onPressed: mouse => pick(mouse)
            onPositionChanged: mouse => pick(mouse)
        }
    }

    Rectangle {
        id: hueStrip
        Layout.fillWidth: true
        Layout.preferredHeight: 14
        radius: 7
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "#ff0000" }
            GradientStop { position: 0.17; color: "#ffff00" }
            GradientStop { position: 0.33; color: "#00ff00" }
            GradientStop { position: 0.5; color: "#00ffff" }
            GradientStop { position: 0.67; color: "#0000ff" }
            GradientStop { position: 0.83; color: "#ff00ff" }
            GradientStop { position: 1.0; color: "#ff0000" }
        }
        Rectangle {
            width: 18; height: 18; radius: 9
            y: -2
            x: picker.hue * hueStrip.width - 9
            color: Qt.hsva(picker.hue, 1, 1, 1)
            border.color: "white"
            border.width: 2
        }
        MouseArea {
            anchors.fill: parent
            anchors.margins: -6
            preventStealing: true
            function pick(mouse) {
                picker.hue = Math.max(0, Math.min(0.999, (mouse.x - 6) / hueStrip.width))
                if (picker.sat === 0) picker.sat = 1
                if (picker.val === 0) picker.val = 1
                picker.emitHsv()
            }
            onPressed: mouse => pick(mouse)
            onPositionChanged: mouse => pick(mouse)
        }
    }

    RowLayout {
        spacing: 8
        Rectangle {
            width: 34; height: 34
            radius: Math.min(4, theme.radius)
            color: picker.color
            border.color: theme.border
        }
        TextField {
            id: hex
            Layout.preferredWidth: 120
            placeholderText: qsTr("Hex")
            leftPadding: 22
            inputMethodHints: Qt.ImhNoPredictiveText
            validator: RegularExpressionValidator { regularExpression: /[0-9a-fA-F]{0,6}/ }
            Label { text: "#"; anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter; color: theme.textMuted }
            onTextEdited: if (text.length === 6) picker.picked("#" + text.toLowerCase())
        }
        Item { Layout.fillWidth: true }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 6
        Repeater {
            // The theme's own colors first, so a static color can match it.
            model: [theme.accent].concat(theme.palette).concat(["#ffffff"])
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: 24; height: 24
                radius: index === 0 ? 12 : Math.min(4, theme.radius)
                color: modelData
                border.color: picker.color.toString() === String(modelData).toLowerCase() ? theme.textStrong : theme.border
                border.width: picker.color.toString() === String(modelData).toLowerCase() ? 2 : 1
                ToolTip.visible: index === 0 && swatchMouse.containsMouse
                ToolTip.text: qsTr("Theme accent")
                MouseArea {
                    id: swatchMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: picker.picked(String(parent.modelData).toLowerCase())
                }
            }
        }
    }
}
