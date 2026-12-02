import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A page's scrolling column with a heading.
ScrollView {
    id: scroll
    property string title
    property string subtitle
    default property alias content: column.data
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        id: column
        width: scroll.availableWidth - 56
        x: 28
        spacing: 16

        Item { Layout.preferredHeight: 8 }
        ColumnLayout {
            spacing: 4
            Label { text: scroll.title; font.pixelSize: 24; font.weight: Font.Bold; color: theme.textStrong }
            Label {
                visible: scroll.subtitle.length > 0
                text: scroll.subtitle
                color: theme.textMuted
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }
}
