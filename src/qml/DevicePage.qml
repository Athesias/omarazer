import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

PageScroll {
    id: page
    readonly property var profile: backend.profile
    readonly property var device: backend.device

    title: qsTr("Power & Scroll")
    subtitle: qsTr("Battery, sleep, and how the scroll wheel behaves.")

    Card {
        title: qsTr("Scroll wheel")
        subtitle: qsTr("Tactile clicks through each notch; free spin glides. The button behind the wheel also switches between them.")
        Segmented {
            model: [{ value: 0, label: qsTr("Tactile") }, { value: 1, label: qsTr("Free spin") }]
            value: page.profile.scroll ? page.profile.scroll.mode : 0
            onPicked: value => backend.set("scroll.mode", value)
        }
        Switch {
            text: qsTr("Smart reel: free spin on its own when you scroll fast")
            checked: page.profile.scroll ? page.profile.scroll.smartReel : false
            onToggled: backend.set("scroll.smartReel", checked)
        }
        Switch {
            text: qsTr("Scroll acceleration: faster flicks scroll further")
            checked: page.profile.scroll ? page.profile.scroll.acceleration : false
            onToggled: backend.set("scroll.acceleration", checked)
        }
    }

    Card {
        title: qsTr("Power")
        RowLayout {
            spacing: 12
            Label { text: qsTr("Sleep after"); color: theme.text; Layout.preferredWidth: 160 }
            Slider {
                id: idle
                Layout.fillWidth: true
                from: 60; to: 900; stepSize: 30
                value: page.profile.power ? page.profile.power.idle : 300
                onMoved: backend.set("power.idle", value)
            }
            Label {
                Layout.preferredWidth: 90
                horizontalAlignment: Text.AlignRight
                color: theme.textMuted
                readonly property int seconds: page.profile.power ? page.profile.power.idle : 300
                text: seconds % 60 === 0 ? qsTr("%n min", "", seconds / 60)
                                         : qsTr("%1 min %2 s").arg(Math.floor(seconds / 60)).arg(seconds % 60)
            }
        }
        RowLayout {
            spacing: 12
            Label { text: qsTr("Low battery warning"); color: theme.text; Layout.preferredWidth: 160 }
            Slider {
                Layout.fillWidth: true
                from: 5; to: 25; stepSize: 1
                value: page.profile.power ? page.profile.power.lowBattery : 10
                onMoved: backend.set("power.lowBattery", value)
            }
            Label {
                Layout.preferredWidth: 90
                horizontalAlignment: Text.AlignRight
                color: theme.textMuted
                text: (page.profile.power ? page.profile.power.lowBattery : 10) + "%"
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: theme.textFaint
            font.pixelSize: 12
            text: qsTr("Below the warning level the mouse dims its lights and blinks to tell you to charge it.")
        }
    }

    Card {
        title: qsTr("About this mouse")
        GridLayout {
            columns: 2
            columnSpacing: 24
            rowSpacing: 6
            Repeater {
                model: [
                    [qsTr("Model"), page.device.name || "—"],
                    [qsTr("Connection"), page.device.available ? (page.device.wireless ? qsTr("HyperSpeed wireless dongle") : qsTr("USB cable")) : "—"],
                    [qsTr("Serial"), page.device.serial || "—"],
                    [qsTr("Firmware"), page.device.awake ? page.device.firmware : "—"],
                    [qsTr("OpenRazer driver"), page.device.driverVersion || "—"],
                    [qsTr("Maximum sensitivity"), qsTr("%1 DPI").arg(page.device.maxDpi.toLocaleString(Qt.locale(), 'f', 0))],
                    [qsTr("Button remapping"), backend.remapper.available ? qsTr("input-remapper (%1)").arg(backend.remapper.state) : qsTr("input-remapper not installed")],
                ]
                delegate: Item {
                    required property var modelData
                    Layout.columnSpan: 2
                    Layout.fillWidth: true
                    implicitHeight: aboutRow.implicitHeight
                    RowLayout {
                        id: aboutRow
                        anchors.fill: parent
                        Label { text: modelData[0]; color: theme.textMuted; Layout.preferredWidth: 180 }
                        Label { text: modelData[1]; color: theme.textStrong; Layout.fillWidth: true; elide: Text.ElideRight }
                    }
                }
            }
        }
    }

    Item { Layout.preferredHeight: 20 }
}
