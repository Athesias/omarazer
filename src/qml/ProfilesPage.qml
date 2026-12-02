import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

PageScroll {
    id: page
    property string renaming: ""

    title: qsTr("Profiles")
    subtitle: qsTr("Each profile keeps its own DPI, polling, lighting, buttons, power and scroll settings. Macros are shared by all of them.")

    Card {
        Repeater {
            model: backend.profiles
            delegate: RowLayout {
                id: row
                required property string modelData
                readonly property bool active: modelData === backend.activeProfile
                Layout.fillWidth: true
                spacing: 12

                RadioButton {
                    checked: row.active
                    onClicked: backend.switchProfile(row.modelData)
                }
                Label {
                    visible: page.renaming !== row.modelData
                    text: row.modelData
                    color: row.active ? theme.textStrong : theme.text
                    font.weight: row.active ? Font.DemiBold : Font.Normal
                    font.pixelSize: 15
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                TextField {
                    id: renameField
                    visible: page.renaming === row.modelData
                    Layout.fillWidth: true
                    text: row.modelData
                    onVisibleChanged: if (visible) { forceActiveFocus(); selectAll() }
                    onAccepted: { backend.renameProfile(row.modelData, text); page.renaming = "" }
                    Keys.onEscapePressed: page.renaming = ""
                }
                Label { visible: row.active; text: qsTr("Active"); color: theme.accent }
                ActionButton {
                    text: qsTr("Rename")
                    onClicked: page.renaming = page.renaming === row.modelData ? "" : row.modelData
                }
                ActionButton {
                    text: qsTr("Delete")
                    enabled: backend.profiles.length > 1
                    onClicked: { deleteDialog.target = row.modelData; deleteDialog.open() }
                }
            }
        }
    }

    Card {
        title: qsTr("New profile")
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TextField {
                id: newName
                Layout.fillWidth: true
                placeholderText: qsTr("Name, like Gaming or Work")
                onAccepted: create.clicked()
            }
            CheckBox { id: copyCurrent; text: qsTr("Start from the current profile"); checked: true }
            ActionButton {
                id: create
                text: qsTr("Create")
                primary: true
                enabled: newName.text.trim().length > 0 && backend.profiles.indexOf(newName.text.trim()) < 0
                onClicked: { if (backend.newProfile(newName.text, copyCurrent.checked)) newName.text = "" }
            }
        }
    }

    Card {
        title: qsTr("Switch from the keyboard")
        subtitle: qsTr("Bind a key in ~/.config/hypr/bindings.lua to run:")
        Label {
            text: "omarazer profile \"" + backend.activeProfile + "\""
            font.family: "monospace"
            color: theme.textStrong
        }
    }

    Item { Layout.preferredHeight: 20 }

    Dialog {
        id: deleteDialog
        property string target
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("Delete “%1”?").arg(target)
        standardButtons: Dialog.Cancel | Dialog.Ok
        Label { text: qsTr("Ctrl+Z brings it back."); color: theme.text }
        onAccepted: backend.deleteProfile(target)
    }
}
