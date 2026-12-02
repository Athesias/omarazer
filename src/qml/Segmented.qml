import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// A row of mutually exclusive choices. model is [{value, label}].
RowLayout {
    id: row
    property var model: []
    property var value
    signal picked(var value)
    spacing: 6

    Repeater {
        model: row.model
        delegate: ActionButton {
            required property var modelData
            readonly property bool chosen: row.value === modelData.value
            text: modelData.label
            primary: chosen
            Material.accent: theme.accent
            onClicked: row.picked(modelData.value)
        }
    }
}
