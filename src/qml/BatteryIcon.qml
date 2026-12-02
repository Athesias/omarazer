import QtQuick

Item {
    id: icon
    property int level: -1
    property bool charging: false
    implicitWidth: 26
    implicitHeight: 13
    Rectangle {
        width: 23; height: 13; radius: 3
        color: "transparent"
        border.color: theme.textMuted
        border.width: 1.5
        Rectangle {
            x: 2.5; y: 2.5
            height: 8
            radius: 1.5
            width: Math.max(0, (parent.width - 5) * Math.max(0, icon.level) / 100)
            color: icon.charging ? theme.accent : icon.level >= 0 && icon.level <= 15 ? theme.danger : theme.textStrong
        }
    }
    Rectangle { x: 23.5; y: 4; width: 2.5; height: 5; radius: 1; color: theme.textMuted }
}
