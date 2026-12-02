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
    // Which set of actions is being edited: "normal", or "hypershift" for
    // while the Hypershift button is held.
    property string editingLayer: "normal"
    readonly property bool takeOver: backend.profile.takeOverButtons === true

    function onboardNote(id) {
        if (id === "MULTI_TRIGGER")
            return qsTr("Razer's multi-function trigger. Out of the box it's Sniper mode: a lower DPI while you hold it.")
        if (id === "DPI_BUTTON")
            return qsTr("Switches to the next DPI stage.")
        return qsTr("Switches the wheel between clicky (tactile) and free-spinning.")
    }
    readonly property string hypershiftButton: backend.profile.hypershift ? backend.profile.hypershift.button : ""
    readonly property bool shifted: editingLayer === "hypershift" && hypershiftButton !== ""

    readonly property var button: {
        for (const b of backend.buttons)
            if (b.id === selected)
                return b
        return backend.buttons.length > 0 ? backend.buttons[0] : null
    }
    // The binding being edited, in the layer being edited.
    readonly property var saved: !button ? { action: "default" }
                                 : shifted ? (button.hypershift && button.hypershift.action ? button.hypershift : { action: "default" })
                                 : (button.binding && button.binding.action ? button.binding : { action: "default" })
    onSavedChanged: draft = Colors.copy(saved)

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
        color: theme.dangerSurface
        Label {
            id: remapError
            anchors.fill: parent
            anchors.margins: 12
            wrapMode: Text.WordWrap
            color: theme.dangerText
            text: !backend.remapper.available
                  ? qsTr("input-remapper isn't installed, so buttons can't be remapped. Install it with: omarchy pkg aur add input-remapper")
                  : qsTr("input-remapper couldn't apply the remaps: %1").arg(backend.remapper.error)
        }
    }

    Card {
        title: qsTr("Hypershift")
        subtitle: qsTr("Hold the Hypershift button and every other button switches to a second action, like Hypershift in Razer Synapse. A button without a Hypershift action keeps its usual one.")
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Label { text: qsTr("Hypershift button"); color: theme.text }
            ComboBox {
                id: hypershiftPicker
                Layout.preferredWidth: 260
                textRole: "label"
                valueRole: "value"
                model: [{ value: "", label: qsTr("None") }].concat(
                           backend.buttons.filter(b => b.holdable).map(b => ({ value: b.id, label: b.label })))
                currentIndex: Math.max(0, model.findIndex(m => m.value === page.hypershiftButton))
                onActivated: {
                    backend.setHypershiftButton(currentValue)
                    if (currentValue === "")
                        page.editingLayer = "normal"
                }
            }
            Item { Layout.fillWidth: true }
            Label { text: qsTr("Editing:"); color: theme.textMuted; visible: page.hypershiftButton !== "" }
            Segmented {
                visible: page.hypershiftButton !== ""
                model: [{ value: "normal", label: qsTr("Normal actions") }, { value: "hypershift", label: qsTr("Hypershift actions") }]
                value: page.shifted ? "hypershift" : "normal"
                onPicked: value => page.editingLayer = value
            }
        }
        Label {
            visible: page.hypershiftButton !== ""
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: theme.textFaint
            font.pixelSize: 12
            text: qsTr("The Hypershift button only shifts while it's set, so its own action is set aside. Hypershift works with OmaRazer closed, like every remap.")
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
            color: theme.surface
            border.color: theme.border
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
            color: theme.surface
            border.color: theme.border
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
                                    color: theme.textStrong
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
                                text: modelData.isHypershift ? qsTr("Hypershift (hold)")
                                    : page.shifted ? modelData.hypershiftDescription
                                    : modelData.fixed ? qsTr("Always left click") : modelData.description
                                color: modelData.isHypershift || (page.shifted ? modelData.hypershiftCustomized : modelData.customized)
                                       ? theme.accent : theme.textMuted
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
            id: editor
            readonly property bool locked: !page.button || page.button.inMouse || page.button.isHypershift
                                           || (page.button.fixed && !page.shifted)
            title: page.button ? (page.shifted ? qsTr("Hypershift + %1").arg(page.button.label) : page.button.label) : ""
            subtitle: !page.button ? ""
                      : page.button.inMouse
                      ? page.onboardNote(page.button.id)
                        + " " + qsTr("The mouse does that itself and sends Linux nothing. Turn on “Let OmaRazer handle them” below to remap it.")
                      : page.button.isHypershift
                      ? qsTr("This is your Hypershift button: hold it to use the Hypershift actions. Pick another Hypershift button, or None, to give it an action again.")
                      : page.button.fixed && !page.shifted
                      ? qsTr("Left click always stays a left click, so a remap can never lock you out. With Hypershift held it can do something else.")
                      : page.shifted ? qsTr("What should it do while Hypershift is held?")
                      : qsTr("What should this button do?")

            ColumnLayout {
                visible: !editor.locked
                Layout.fillWidth: true
                spacing: 12

                ComboBox {
                    id: actionBox
                    Layout.fillWidth: true
                    textRole: "label"
                    valueRole: "value"
                    model: [
                        { value: "default", label: page.shifted ? qsTr("Same as without Hypershift") : qsTr("Default") },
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
                    Label { text: qsTr("or add a key:"); color: theme.textMuted }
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
                    color: theme.textFaint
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
                    Label { text: qsTr("notches"); color: theme.textMuted }
                }

                Label {
                    Layout.fillWidth: true
                    color: theme.text
                    text: page.shifted && page.draft.action === "default"
                          ? qsTr("Will do: the same as without Hypershift")
                          : qsTr("Will do: %1").arg(backend.describeBinding(page.draft))
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    spacing: 8
                    ActionButton {
                        text: qsTr("Save")
                        primary: true
                        enabled: JSON.stringify(page.draft) !== JSON.stringify(page.saved)
                        onClicked: backend.setBinding(page.selected, page.draft, page.shifted)
                    }
                    ActionButton {
                        text: qsTr("Reset to default")
                        enabled: page.saved.action !== "default"
                        onClicked: backend.setBinding(page.selected, { action: "default" }, page.shifted)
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
        title: qsTr("The mouse's own buttons")
        subtitle: page.takeOver
                  ? qsTr("OmaRazer handles the multi-function trigger, the DPI button and the scroll-mode button, so give them any action above. While it does, the trigger no longer slows to Sniper DPI, the DPI button no longer switches stages, and the wheel stays in the scroll mode set on Power & Scroll.")
                  : qsTr("The multi-function trigger (Sniper mode: a lower DPI while you hold it), the DPI button and the scroll-mode button behind the wheel do their jobs inside the mouse and send nothing to Linux. Let OmaRazer handle them to remap them, or to make the trigger your Hypershift button.")

        Switch {
            text: qsTr("Let OmaRazer handle them")
            checked: page.takeOver
            onToggled: backend.setTakeOverButtons(checked)
        }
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
            Label { text: qsTr("Press a button on your mouse"); font.pixelSize: 18; font.weight: Font.DemiBold; color: theme.textStrong }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: backend.learnError ? theme.dangerText : theme.text
                text: backend.learnError ? backend.learnError
                                         : qsTr("Any button except left click. Remaps pause until you're done.")
            }
            ActionButton { text: qsTr("Cancel"); Layout.alignment: Qt.AlignRight; onClicked: learnPopup.close() }
        }
    }
}
