import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1240
    height: 800
    minimumWidth: 900
    minimumHeight: 620
    visible: true
    title: "OmaRazer"
    color: theme.background

    // Light themes get light controls; every color comes from the theme.
    Material.theme: theme.dark ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.background: theme.surface
    Material.foreground: theme.text
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property int page: 0
    // Typing in a field, capturing a shortcut or recording a macro must not
    // trigger the single-key shortcuts.
    readonly property bool typing: buttonsPage.capturing || macrosPage.capturing || (activeFocusItem !== null && activeFocusItem.hasOwnProperty("cursorPosition"))
    readonly property var device: backend.device

    readonly property var pages: [
        { title: qsTr("Overview"), icon: "◉" },
        { title: qsTr("Performance"), icon: "⌖" },
        { title: qsTr("Lighting"), icon: "✦" },
        { title: qsTr("Buttons"), icon: "⌘" },
        { title: qsTr("Macros"), icon: "⏺" },
        { title: qsTr("Power & Scroll"), icon: "⚡" },
        { title: qsTr("Profiles"), icon: "☰" },
    ]

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Shift+?"; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; enabled: win.helpVisible; onActivated: win.helpVisible = false }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: backend.cycleStage(1) }
    Shortcut { sequence: "Shift+Space"; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: backend.cycleStage(-1) }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo, "Ctrl+Shift+Z"]; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: backend.redo() }
    Shortcut { sequence: "Ctrl+Tab"; context: Qt.ApplicationShortcut; onActivated: win.page = (win.page + 1) % win.pages.length }
    Shortcut { sequence: "Ctrl+Shift+Tab"; context: Qt.ApplicationShortcut; onActivated: win.page = (win.page + win.pages.length - 1) % win.pages.length }
    Repeater {
        model: 7
        delegate: Item {
            required property int index
            Shortcut {
                sequence: String(index + 1)
                context: Qt.ApplicationShortcut
                enabled: !win.typing
                onActivated: win.page = index
            }
        }
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        RowLayout {
            anchors.fill: parent
            spacing: 0

            // Sidebar
            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: 232
                color: theme.sunken
                Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: theme.border }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 4

                    RowLayout {
                        Layout.bottomMargin: 14
                        Layout.topMargin: 6
                        spacing: 10
                        Image {
                            source: "qrc:/omarazer.svg"
                            sourceSize: Qt.size(30, 30)
                        }
                        Label {
                            text: "OmaRazer"
                            font.pixelSize: 19
                            font.weight: Font.Bold
                            color: theme.textStrong
                        }
                    }

                    Repeater {
                        model: win.pages
                        delegate: ItemDelegate {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            highlighted: win.page === index
                            onClicked: win.page = index
                            contentItem: RowLayout {
                                spacing: 12
                                Label {
                                    text: modelData.icon
                                    color: win.page === index ? theme.accent : theme.textMuted
                                    font.pixelSize: 15
                                    Layout.preferredWidth: 18
                                    horizontalAlignment: Text.AlignHCenter
                                }
                                Label {
                                    text: modelData.title
                                    color: win.page === index ? theme.textStrong : theme.text
                                    font.weight: win.page === index ? Font.DemiBold : Font.Normal
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                Label { text: String(index + 1); color: theme.textFaint; font.pixelSize: 11 }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Label { text: qsTr("Profile"); color: theme.textMuted; font.pixelSize: 12 }
                    ComboBox {
                        Layout.fillWidth: true
                        model: backend.profiles
                        currentIndex: backend.profiles.indexOf(backend.activeProfile)
                        onActivated: index => backend.switchProfile(backend.profiles[index])
                    }

                    RowLayout {
                        Layout.topMargin: 8
                        spacing: 8
                        visible: win.device.available
                        BatteryIcon {
                            level: win.device.battery
                            charging: win.device.charging
                        }
                        Label {
                            text: !win.device.awake ? qsTr("Asleep")
                                : win.device.battery < 0 ? qsTr("Battery unknown")
                                : (win.device.charging ? qsTr("%1% · charging") : qsTr("%1%")).arg(win.device.battery)
                            color: theme.text
                            font.pixelSize: 12
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: win.device.awake ? qsTr("%1 DPI").arg(win.device.dpiX.toLocaleString(Qt.locale(), 'f', 0)) : ""
                            color: theme.textMuted
                            font.pixelSize: 12
                        }
                    }
                    Label {
                        Layout.topMargin: 6
                        text: qsTr("Press ? for shortcuts")
                        color: theme.textFaint
                        font.pixelSize: 11
                    }
                }
            }

            // Content
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // What's wrong, said plainly.
                Rectangle {
                    objectName: "deviceBanner"
                    Layout.fillWidth: true
                    visible: !win.device.available || !win.device.awake
                    implicitHeight: banner.implicitHeight + 24
                    color: !win.device.available ? theme.dangerSurface : theme.infoSurface
                    ColumnLayout {
                        id: banner
                        anchors.fill: parent
                        anchors.margins: 12
                        anchors.leftMargin: 24
                        spacing: 2
                        Label {
                            text: !win.device.available ? win.device.problem
                                                         : qsTr("Your mouse is asleep")
                            font.weight: Font.DemiBold
                            color: theme.textStrong
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            color: theme.text
                            text: !win.device.available ? win.device.problemDetail
                                : qsTr("Move it or click a button to wake it up. Changes made meanwhile are sent when it wakes.")
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: win.device.refresh()
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: win.page

                    OverviewPage { onNavigate: page => win.page = page }
                    PerformancePage {}
                    LightingPage {}
                    ButtonsPage { id: buttonsPage; objectName: "buttonsPage"; onNavigate: page => win.page = page }
                    MacrosPage { id: macrosPage }
                    DevicePage {}
                    ProfilesPage {}
                }
            }
        }

        HelpOverlay {
            anchors.fill: parent
            visible: win.helpVisible
            onClosed: win.helpVisible = false
        }

        // Short confirmations and errors from the device, bottom center.
        Rectangle {
            id: toast
            property string text
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 24
            width: toastLabel.implicitWidth + 32
            height: 40
            radius: Math.min(8, theme.radius)
            color: theme.raised
            border.color: theme.borderStrong
            opacity: toastTimer.running ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 180 } }
            Label { id: toastLabel; anchors.centerIn: parent; text: toast.text; color: theme.textStrong }
            Timer { id: toastTimer; interval: 3500 }
            Connections {
                target: win.device
                function onFailed(message) { toast.text = qsTr("The mouse refused: %1").arg(message); toastTimer.restart() }
            }
            Connections {
                target: backend
                function onMessage(text) { toast.text = text; toastTimer.restart() }
            }
        }
    }
}
