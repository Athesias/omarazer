import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// A titled panel. Children go into the column under the title.
Rectangle {
    id: card
    property string title
    property string subtitle
    default property alias content: column.data
    property alias spacing: column.spacing

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 36
    radius: theme.radius
    color: "#151518"
    border.color: "#232328"

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        ColumnLayout {
            visible: card.title.length > 0
            spacing: 2
            Label {
                text: card.title
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: "#ececef"
            }
            Label {
                visible: card.subtitle.length > 0
                text: card.subtitle
                color: "#8d8d96"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }
}
