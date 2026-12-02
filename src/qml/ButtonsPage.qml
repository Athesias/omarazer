import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

PageScroll {
    id: page
    signal navigate(int page)
    property bool capturing: shortcutField.capturing
    property string selected: "BTN_SIDE"
    property var draft: ({ action: "default" })
    property string lastPressed: ""

    readonly property var button: {
        for (const b of backend.buttons)
            if (b.id === selected)
                return b
        return backend.buttons.length > 0 ? backend.buttons[0] : null
    }
    onButtonChanged: if (button) draft = Colors.copy(button.binding && button.binding.action ? button.binding : { action: "default" })

    title: qsTr("Buttons")
    subtitle: qsTr("Give any button a key, a shortcut, a macro or text to type. Remaps run through input-remapper, so they keep working with OmaRazer closed.")

    Connections {
        target: backend
        function onLearned(input) {
            if (input === "BTN_LEFT")
                return
            page.lastPressed = input
            if (learnPopup.opened) {
                backend.stopLearning()
                learnPopup.close()
                let known = false
                for (const b of backend.buttons)
                    known = known || b.id === input
                if (!known)
                    backend.setBinding(input, { action: "default" })
                page.selected = input
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        visible: backend.remapper.state === "error" || !backend.remapper.available
        implicitHeight: remapError.implicitHeight + 24
        radius: theme.radius
        color: "#3a1d1d"
        Label {
            id: remapError
            anchors.fill: parent
            anchors.margins: 12
            wrapMode: Text.WordWrap
            color: "#ffd0cc"
            text: !backend.remapper.available
                  ? qsTr("input-remapper isn't installed, so buttons can't be remapped. Install it with: omarchy pkg aur add input-remapper")
                  : qsTr("input-remapper couldn't apply the remaps: %1").arg(backend.remapper.error)
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 220
            Layout.preferredHeight: 400
            Layout.alignment: Qt.AlignTop
            radius: theme.radius
            color: "#151518"
            border.color: "#232328"
            MouseView {
                anchors.fill: parent
                anchors.margins: 16
                showLeds: false
                buttonsInteractive: true
                selectedButton: page.selected
                onButtonClicked: id => page.selected = id
            }
        }

        // The buttons
        Rectangle {
            Layout.preferredWidth: 250
            Layout.alignment: Qt.AlignTop
            implicitHeight: list.implicitHeight + 16
            radius: theme.radius
            color: "#151518"
            border.color: "#232328"
            ColumnLayout {
                id: list
                anchors.fill: parent
                anchors.margins: 8
                spacing: 2
                Repeater {
                    model: backend.buttons
                    delegate: ItemDelegate {
                        required property var modelData
                        Layout.fillWidth: true
                        highlighted: page.selected === modelData.id
                        onClicked: page.selected = modelData.id
                        contentItem: ColumnLayout {
                            spacing: 1
                            RowLayout {
                                Label {
                                    text: modelData.label
                                    color: "#ececef"
                                    font.weight: Font.DemiBold
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                Rectangle {
                                    visible: page.lastPressed === modelData.id
                                    width: 8; height: 8; radius: 4
                                    color: theme.accent
                                }
                            }
                            Label {
                                text: modelData.fixed ? qsTr("Always left click") : modelData.description
                                color: modelData.customized ? theme.accent : "#8d8d96"
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
                ActionButton {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    text: qsTr("Learn a button…")
                    onClicked: { backend.startLearning(); learnPopup.open() }
                }
            }
        }

        // The editor
        Card {
            Layout.alignment: Qt.AlignTop
            Layout.minimumWidth: 320
            title: page.button ? page.button.label : ""
            subtitle: page.button && page.button.fixed
                      ? qsTr("Left click always stays a left click, so a remap can never lock you out.")
                      : qsTr("What should this button do?")

            ColumnLayout {
                visible: page.button && !page.button.fixed
                Layout.fillWidth: true
                spacing: 12

                ComboBox {
                    id: actionBox
                    Layout.fillWidth: true
                    textRole: "label"
                    valueRole: "value"
                    model: [
                        { value: "default", label: qsTr("Default") },
                        { value: "keys", label: qsTr("Key or shortcut") },
                        { value: "mouse", label: qsTr("Mouse button") },
                        { value: "macro", label: qsTr("Macro") },
                        { value: "text", label: qsTr("Type text") },
                        { value: "scroll", label: qsTr("Scroll") },
                        { value: "disabled", label: qsTr("Disabled") },
                    ]
                    currentIndex: Math.max(0, model.findIndex(a => a.value === page.draft.action))
                    onActivated: {
                        const d = { action: currentValue }
                        if (currentValue === "mouse") d.keys = ["BTN_MIDDLE"]
                        if (currentValue === "scroll") { d.direction = "up"; d.amount = 1 }
                        if (currentValue === "macro" && backend.macros.length > 0) d.macro = backend.macros[0].id
                        page.draft = d
                    }
                }

                ShortcutField {
                    id: shortcutField
                    visible: page.draft.action === "keys"
                    Layout.fillWidth: true
                    keys: page.draft.keys || []
                    onCaptured: keys => page.draft = { action: "keys", keys: keys }
                }

                RowLayout {
                    visible: page.draft.action === "keys"
                    spacing: 8
                    Label { text: qsTr("or add a key:"); color: "#8d8d96" }
                    ComboBox {
                        id: keyPicker
                        Layout.preferredWidth: 220
                        model: backend.commonKeys()
                        displayText: qsTr("Choose…")
                        delegate: ItemDelegate {
                            required property string modelData
                            width: keyPicker.width
                            text: backend.keyLabel(modelData)
                        }
                        onActivated: index => {
                            const keys = (page.draft.keys || []).slice()
                            const key = backend.commonKeys()[index]
                            if (keys.indexOf(key) < 0) keys.push(key)
                            page.draft = { action: "keys", keys: keys }
                        }
                    }
                    ActionButton { text: qsTr("Clear"); onClicked: page.draft = { action: "keys", keys: [] } }
                }

                ComboBox {
                    visible: page.draft.action === "mouse"
                    Layout.fillWidth: true
                    textRole: "label"
                    valueRole: "value"
                    model: [
                        { value: "BTN_LEFT", label: qsTr("Left click") },
                        { value: "BTN_RIGHT", label: qsTr("Right click") },
                        { value: "BTN_MIDDLE", label: qsTr("Middle click") },
                        { value: "BTN_SIDE", label: qsTr("Back") },
                        { value: "BTN_EXTRA", label: qsTr("Forward") },
                    ]
                    currentIndex: Math.max(0, model.findIndex(a => a.value === (page.draft.keys || [])[0]))
                    onActivated: page.draft = { action: "mouse", keys: [currentValue] }
                }

                RowLayout {
                    visible: page.draft.action === "macro"
                    Layout.fillWidth: true
                    spacing: 8
                    ComboBox {
                        Layout.fillWidth: true
                        enabled: backend.macros.length > 0
                        model: backend.macros
                        textRole: "name"
                        valueRole: "id"
                        displayText: backend.macros.length === 0 ? qsTr("No macros yet") : currentText
                        currentIndex: Math.max(0, backend.macros.findIndex(m => m.id === page.draft.macro))
                        onActivated: page.draft = { action: "macro", macro: currentValue }
                    }
                    ActionButton { text: qsTr("Macros…"); onClicked: page.navigate(4) }
                }

                TextField {
                    visible: page.draft.action === "text"
                    Layout.fillWidth: true
                    placeholderText: qsTr("Text to type")
                    text: page.draft.text || ""
                    onTextEdited: page.draft = { action: "text", text: text }
                }
                Label {
                    visible: page.draft.action === "text"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: "#6f6f78"
                    font.pixelSize: 12
                    text: qsTr("Typed as a US keyboard would: letters, digits and common symbols.")
                }

                RowLayout {
                    visible: page.draft.action === "scroll"
                    spacing: 8
                    Segmented {
                        model: [{ value: "up", label: qsTr("Up") }, { value: "down", label: qsTr("Down") },
                                { value: "left", label: qsTr("Left") }, { value: "right", label: qsTr("Right") }]
                        value: page.draft.direction
                        onPicked: value => page.draft = { action: "scroll", direction: value, amount: page.draft.amount || 1 }
                    }
                    SpinBox {
                        from: 1; to: 20
                        value: page.draft.amount || 1
                        onValueModified: page.draft = { action: "scroll", direction: page.draft.direction, amount: value }
                    }
                    Label { text: qsTr("notches"); color: "#8d8d96" }
                }

                Label {
                    Layout.fillWidth: true
                    color: "#c8c8ce"
                    text: qsTr("Will do: %1").arg(backend.describeBinding(page.draft))
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    spacing: 8
                    ActionButton {
                        text: qsTr("Save")
                        primary: true
                        enabled: JSON.stringify(page.draft) !== JSON.stringify(page.button && page.button.binding && page.button.binding.action ? page.button.binding : { action: "default" })
                        onClicked: backend.setBinding(page.selected, page.draft)
                    }
                    ActionButton {
                        text: qsTr("Reset to default")
                        enabled: page.button && page.button.customized
                        onClicked: backend.setBinding(page.selected, { action: "default" })
                    }
                    Item { Layout.fillWidth: true }
                    ActionButton {
                        visible: page.button && page.button.learned
                        text: qsTr("Forget button")
                        onClicked: { backend.forgetButton(page.selected); page.selected = "BTN_SIDE" }
                    }
                }
            }
        }
    }

    Card {
        title: qsTr("Buttons the mouse handles itself")
        subtitle: qsTr("The sensitivity clutch, the DPI button and the scroll-mode button behind the wheel do their jobs inside the mouse and send nothing to Linux, so they can't be remapped here. Use “Learn a button” to check any button: if it lights up, it can be remapped.")
    }

    Item { Layout.preferredHeight: 20 }

    Popup {
        id: learnPopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: 420
        padding: 24
        closePolicy: Popup.CloseOnEscape
        onClosed: backend.stopLearning()
        ColumnLayout {
            anchors.fill: parent
            spacing: 12
            Label { text: qsTr("Press a button on your mouse"); font.pixelSize: 18; font.weight: Font.DemiBold; color: "#f2f2f4" }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: backend.learnError ? "#ff8a80" : "#b4b4bb"
                text: backend.learnError ? backend.learnError
                                         : qsTr("Any button except left click. Remaps pause until you're done.")
            }
            ActionButton { text: qsTr("Cancel"); Layout.alignment: Qt.AlignRight; onClicked: learnPopup.close() }
        }
    }
}
