import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

// One lighting preset: a strip of the colors it puts on the mouse (wheel,
// logo, then the underglow; for a spectrum or wave, its colors in order),
// its name, and a delete button for the user's own.
Rectangle {
    id: chip
    property var preset: ({})
    signal picked()
    signal removed()

    readonly property var look: Colors.presetPreview(preset, theme)
    readonly property bool active: preset.active === true

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 36
    radius: Math.min(6, theme.radius)
    color: active ? theme.mix(theme.raised, theme.accent, 0.22)
         : hover.hovered ? theme.mix(theme.raised, theme.textStrong, 0.07) : theme.raised
    border.color: active ? theme.accent : theme.border
    border.width: active ? 2 : 1

    MouseArea {
        id: hover
        readonly property bool hovered: containsMouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: chip.picked()
    }

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 8

        // Wheel and logo, a gap, then the underglow.
        Row {
            spacing: 0
            Repeater {
                model: [1, 0, -1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
                delegate: Rectangle {
                    required property int modelData
                    required property int index
                    width: modelData < 0 ? 3 : 4
                    height: 16
                    // A cycle shows its colors in order.
                    color: modelData < 0 ? "transparent"
                         : chip.look.colors[chip.look.cycle ? (index < 2 ? index : index - 1) : modelData] || theme.raised
                }
            }
        }
        Label {
            text: chip.preset.name
            color: chip.active ? theme.textStrong : theme.text
            font.weight: chip.active ? Font.DemiBold : Font.Normal
        }
        Label {
            visible: !chip.preset.builtin
            text: "×"
            font.pixelSize: 16
            color: removeHover.containsMouse ? theme.dangerText : theme.textFaint
            MouseArea {
                id: removeHover
                anchors.fill: parent
                anchors.margins: -6
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: chip.removed()
            }
            ToolTip.visible: removeHover.containsMouse
            ToolTip.delay: 500
            ToolTip.text: qsTr("Delete this preset")
        }
    }
}
