import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Click, then press a key or a combination. The keys are recorded as Linux
// key names, from the Wayland key event's scan code.
Rectangle {
    id: field
    property var keys: []
    property bool capturing: false
    property var held: []
    property var combo: []
    signal captured(var keys)

    implicitHeight: 48
    radius: Math.min(6, theme.radius)
    color: capturing ? theme.raised : theme.sunken
    border.color: capturing ? theme.accent : theme.border
    border.width: capturing ? 2 : 1

    function labels(list) {
        return list.map(k => backend.keyLabel(k)).join(" + ")
    }

    Label {
        anchors.fill: parent
        anchors.leftMargin: 14
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: field.capturing || field.keys.length > 0 ? theme.textStrong : theme.textFaint
        text: field.capturing ? (field.combo.length > 0 ? field.labels(field.combo) : qsTr("Press keys… (Esc cancels)"))
                              : field.keys.length > 0 ? field.labels(field.keys) : qsTr("Click to record a shortcut")
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: { field.combo = []; field.held = []; field.capturing = true; catcher.forceActiveFocus() }
    }

    Item {
        id: catcher
        focus: field.capturing
        onActiveFocusChanged: if (!activeFocus) field.capturing = false
        Keys.onPressed: event => {
            event.accepted = true
            if (event.isAutoRepeat)
                return
            if (event.key === Qt.Key_Escape && field.combo.length === 0) {
                field.capturing = false
                return
            }
            const name = backend.keyName(event.nativeScanCode)
            if (!name)
                return
            if (field.combo.indexOf(name) < 0)
                field.combo = field.combo.concat([name])
            if (field.held.indexOf(name) < 0)
                field.held = field.held.concat([name])
        }
        Keys.onReleased: event => {
            event.accepted = true
            if (event.isAutoRepeat)
                return
            const name = backend.keyName(event.nativeScanCode)
            field.held = field.held.filter(k => k !== name)
            // The combination is done once every key in it is up again.
            if (field.held.length === 0 && field.combo.length > 0) {
                field.captured(field.combo)
                field.capturing = false
            }
        }
    }
}
