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
        readonly property color base: control.danger ? theme.danger : control.primary ? theme.accent : theme.raised
        color: !control.enabled ? theme.surface
             : control.down ? theme.mix(base, theme.background, 0.25)
             : control.hovered ? theme.mix(base, theme.textStrong, control.primary || control.danger ? 0.08 : 0.07)
             : base
        border.color: control.primary || control.danger ? "transparent" : control.visualFocus ? theme.accent : theme.border
        border.width: 1
    }
    contentItem: Label {
        text: control.text
        color: !control.enabled ? theme.textFaint : control.danger ? theme.onColor(theme.danger) : control.primary ? theme.accentForeground : theme.textStrong
        font.weight: control.primary ? Font.DemiBold : Font.Medium
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
