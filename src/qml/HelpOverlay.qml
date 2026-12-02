import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: overlay
    signal closed()
    color: "#cc000000"

    MouseArea { anchors.fill: parent; onClicked: overlay.closed() }

    Rectangle {
        anchors.centerIn: parent
        width: 460
        height: grid.implicitHeight + 80
        radius: theme.radius
        color: theme.surface
        border.color: theme.border

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 28
            spacing: 16
            Label { text: qsTr("Keyboard shortcuts"); font.pixelSize: 18; font.weight: Font.Bold; color: theme.textStrong }
            GridLayout {
                id: grid
                columns: 2
                columnSpacing: 24
                rowSpacing: 8
                Repeater {
                    model: [
                        ["1 – 7", qsTr("Go to a page")],
                        ["Ctrl+Tab", qsTr("Next page")],
                        ["Space", qsTr("Next DPI stage")],
                        ["Shift+Space", qsTr("Previous DPI stage")],
                        ["Ctrl+Z", qsTr("Undo")],
                        ["Ctrl+Shift+Z", qsTr("Redo")],
                        ["?", qsTr("Show or hide this list")],
                        ["Q", qsTr("Quit")],
                    ]
                    delegate: Item {
                        required property var modelData
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        implicitHeight: helpRow.implicitHeight
                        RowLayout {
                            id: helpRow
                            anchors.fill: parent
                            Rectangle {
                                Layout.preferredWidth: 130
                                implicitHeight: 26
                                radius: Math.min(4, theme.radius)
                                color: theme.border
                                Label { anchors.centerIn: parent; text: modelData[0]; color: theme.textStrong; font.family: "monospace" }
                            }
                            Label { text: modelData[1]; color: theme.text; Layout.leftMargin: 12; Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft }
                        }
                    }
                }
            }
        }
    }
}
