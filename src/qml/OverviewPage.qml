import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

PageScroll {
    id: page
    signal navigate(int page)
    readonly property var device: backend.device
    readonly property var profile: backend.profile
    readonly property var preview: Colors.preview(profile.lighting, theme)

    title: device.available ? device.name : qsTr("Razer Basilisk V3 Pro 35K")
    subtitle: device.available
              ? qsTr("Profile “%1” · firmware %2").arg(backend.activeProfile).arg(device.awake ? device.firmware : "—")
              : ""

    RowLayout {
        Layout.fillWidth: true
        spacing: 24

        MouseView {
            Layout.preferredWidth: 300
            Layout.preferredHeight: 470
            Layout.alignment: Qt.AlignTop
            ledColors: page.preview.colors
            cycle: page.preview.cycle
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            columns: 2
            columnSpacing: 16
            rowSpacing: 16

            Card {
                title: qsTr("Battery")
                Layout.preferredWidth: 1
                Layout.horizontalStretchFactor: 1
                RowLayout {
                    spacing: 12
                    Label {
                        text: page.device.battery < 0 ? "–" : page.device.battery.toLocaleString(Qt.locale(), 'f', 0) + "%"
                        font.pixelSize: 34
                        font.weight: Font.Bold
                        color: page.device.battery < 0 ? theme.textFaint : theme.textStrong
                    }
                    Label {
                        text: page.device.charging ? qsTr("Charging") : page.device.awake ? qsTr("On battery") : qsTr("Asleep")
                        color: page.device.charging ? theme.accent : theme.textMuted
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    from: 0; to: 100
                    value: Math.max(0, page.device.battery)
                }
            }

            Card {
                title: qsTr("Sensitivity")
                Layout.preferredWidth: 1
                Layout.horizontalStretchFactor: 1
                Label {
                    text: page.device.awake
                          ? (page.device.dpiX === page.device.dpiY
                             ? qsTr("%1 DPI").arg(page.device.dpiX.toLocaleString(Qt.locale(), 'f', 0))
                             : qsTr("%1 × %2 DPI").arg(page.device.dpiX.toLocaleString(Qt.locale(), 'f', 0)).arg(page.device.dpiY.toLocaleString(Qt.locale(), 'f', 0)))
                          : "–"
                    font.pixelSize: 34
                    font.weight: Font.Bold
                    color: page.device.awake ? theme.textStrong : theme.textFaint
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: page.profile.dpi ? page.profile.dpi.stages : []
                        delegate: ActionButton {
                            required property var modelData
                            required property int index
                            readonly property bool active: page.profile.dpi.active === index + 1
                            text: modelData.x.toLocaleString(Qt.locale(), 'f', 0)
                            primary: active
                            onClicked: backend.selectStage(index + 1)
                        }
                    }
                }
                Label { text: qsTr("Space cycles stages"); color: theme.textFaint; font.pixelSize: 12 }
            }

            Card {
                title: qsTr("Polling rate")
                Layout.preferredWidth: 1
                Layout.horizontalStretchFactor: 1
                Label {
                    text: qsTr("%1 Hz").arg((page.profile.pollRate || 0).toLocaleString(Qt.locale(), 'f', 0))
                    font.pixelSize: 34
                    font.weight: Font.Bold
                    color: theme.textStrong
                }
                ActionButton { text: qsTr("Change"); onClicked: page.navigate(1) }
            }

            Card {
                title: qsTr("Lighting")
                Layout.preferredWidth: 1
                Layout.horizontalStretchFactor: 1
                Label {
                    text: ({
                        "static": qsTr("Static color"), "theme": qsTr("Omarchy theme"), "spectrum": qsTr("Spectrum"),
                        "wave": qsTr("Wave"), "zones": qsTr("Zones"), "custom": qsTr("Per-LED"), "off": qsTr("Off")
                    })[page.profile.lighting ? page.profile.lighting.mode : "spectrum"]
                    font.pixelSize: 26
                    font.weight: Font.Bold
                    color: theme.textStrong
                }
                ActionButton { text: qsTr("Change"); onClicked: page.navigate(2) }
            }

            Card {
                title: qsTr("Buttons & macros")
                Layout.columnSpan: 2
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: theme.text
                    readonly property int count: Object.keys(page.profile.buttons || {}).length
                    text: count === 0 ? qsTr("Every button does what it does out of the box.")
                                      : qsTr("%n button(s) remapped in this profile.", "", count)
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    visible: backend.remapper.state === "error"
                    color: theme.dangerText
                    text: backend.remapper.error
                }
                ActionButton { text: qsTr("Edit buttons"); onClicked: page.navigate(3) }
            }
        }
    }
}
