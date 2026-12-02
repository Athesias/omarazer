import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// OmaRazer's button: quiet by default, filled with the theme accent when
// it's the primary action or the chosen option, red when it stops something.
Button {
    id: control
    property bool primary: false
    property bool danger: false

    leftPadding: 16
    rightPadding: 16
    topPadding: 8
    bottomPadding: 8

    background: Rectangle {
        implicitWidth: 64
        implicitHeight: 36
        radius: Math.min(6, theme.radius)
        readonly property color base: control.danger ? "#c0392b" : control.primary ? theme.accent : "#1e1e23"
        color: !control.enabled ? "#18181b"
             : control.down ? Qt.darker(base, 1.25)
             : control.hovered ? Qt.lighter(base, control.primary || control.danger ? 1.08 : 1.35)
             : base
        border.color: control.primary || control.danger ? "transparent" : control.visualFocus ? theme.accent : "#2e2e35"
        border.width: 1
    }
    contentItem: Label {
        text: control.text
        color: !control.enabled ? "#55555e" : control.danger ? "white" : control.primary ? theme.accentForeground : "#e4e4e8"
        font.weight: control.primary ? Font.DemiBold : Font.Medium
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
