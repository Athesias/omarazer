import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

PageScroll {
    id: page
    property bool capturing: recording
    property string selectedId: backend.macros.length > 0 ? backend.macros[0].id : ""
    property var draft: null
    property bool recording: false
    property bool recordDelays: true
    property real lastEventTime: 0
    property var heldKeys: []

    readonly property var saved: {
        for (const m of backend.macros)
            if (m.id === selectedId)
                return m
        return null
    }
    readonly property bool dirty: draft !== null && JSON.stringify(draft) !== JSON.stringify(saved)

    onSavedChanged: if (!dirty || draft === null || draft.id !== selectedId) draft = saved ? Colors.copy(saved) : null

    title: qsTr("Macros")
    subtitle: qsTr("Sequences of keys, clicks, pauses and text. Put one on a button under Buttons; every profile shares them.")

    function newMacro() {
        draft = { id: "", name: qsTr("New macro"), mode: "once", repeat: 2, steps: [] }
        selectedId = ""
    }
    function save() {
        if (!draft)
            return
        const id = backend.saveMacro(draft)
        selectedId = id
        draft = Colors.copy(saved)
    }
    function addStep(step) {
        const d = Colors.copy(draft)
        d.steps.push(step)
        draft = d
    }
    function updateStep(index, step) {
        const d = Colors.copy(draft)
        d.steps[index] = step
        draft = d
    }
    function moveStep(index, by) {
        const d = Colors.copy(draft)
        const to = index + by
        if (to < 0 || to >= d.steps.length)
            return
        const s = d.steps.splice(index, 1)[0]
        d.steps.splice(to, 0, s)
        draft = d
    }
    function removeStep(index) {
        const d = Colors.copy(draft)
        d.steps.splice(index, 1)
        draft = d
    }

    function recordEvent(type, key) {
        const now = Date.now()
        if (recordDelays && lastEventTime > 0) {
            const ms = Math.max(10, Math.round((now - lastEventTime) / 10) * 10)
            addStep({ type: "wait", ms: Math.min(ms, 5000) })
        }
        lastEventTime = now
        addStep({ type: type, key: key })
    }
    function startRecording() {
        if (!draft) newMacro()
        lastEventTime = 0
        heldKeys = []
        recording = true
        recorder.forceActiveFocus()
    }
    // Without delays, a press right after its own release reads better as a
    // single tap.
    function stopRecording() {
        recording = false
        const d = Colors.copy(draft)
        const steps = []
        for (let i = 0; i < d.steps.length; ++i) {
            const s = d.steps[i], n = d.steps[i + 1]
            if (s.type === "down" && n && n.type === "up" && n.key === s.key) {
                steps.push({ type: "tap", key: s.key })
                ++i
            } else {
                steps.push(s)
            }
        }
        d.steps = steps
        draft = d
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        // The list
        Rectangle {
            Layout.preferredWidth: 260
            Layout.alignment: Qt.AlignTop
            implicitHeight: macroList.implicitHeight + 16
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            ColumnLayout {
                id: macroList
                anchors.fill: parent
                anchors.margins: 8
                spacing: 2
                Label {
                    visible: backend.macros.length === 0
                    Layout.fillWidth: true
                    Layout.margins: 10
                    wrapMode: Text.WordWrap
                    color: theme.textMuted
                    text: qsTr("No macros yet.")
                }
                Repeater {
                    model: backend.macros
                    delegate: ItemDelegate {
                        required property var modelData
                        Layout.fillWidth: true
                        highlighted: page.selectedId === modelData.id
                        text: modelData.name
                        onClicked: { page.selectedId = modelData.id; page.draft = Colors.copy(modelData) }
                    }
                }
                ActionButton {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    text: qsTr("New macro")
                    onClicked: page.newMacro()
                }
            }
        }

        // The editor
        Card {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: 1
            visible: page.draft !== null
            title: page.draft && page.draft.id ? qsTr("Edit macro") : qsTr("New macro")

            TextField {
                Layout.fillWidth: true
                placeholderText: qsTr("Name")
                text: page.draft ? page.draft.name : ""
                onTextEdited: { const d = Colors.copy(page.draft); d.name = text; page.draft = d }
            }

            RowLayout {
                spacing: 10
                Label { text: qsTr("When pressed:"); color: theme.text }
                ComboBox {
                    Layout.preferredWidth: 250
                    textRole: "label"
                    valueRole: "value"
                    model: [
                        { value: "once", label: qsTr("Play once") },
                        { value: "repeat", label: qsTr("Play several times") },
                        { value: "hold", label: qsTr("Repeat while held") },
                        { value: "toggle", label: qsTr("Repeat until pressed again") },
                    ]
                    currentIndex: page.draft ? Math.max(0, model.findIndex(a => a.value === page.draft.mode)) : 0
                    onActivated: { const d = Colors.copy(page.draft); d.mode = currentValue; page.draft = d }
                }
                SpinBox {
                    visible: page.draft && page.draft.mode === "repeat"
                    from: 2; to: 999
                    value: page.draft ? page.draft.repeat || 2 : 2
                    onValueModified: { const d = Colors.copy(page.draft); d.repeat = value; page.draft = d }
                }
                Label { visible: page.draft && page.draft.mode === "repeat"; text: qsTr("times"); color: theme.textMuted }
            }

            // Recorder
            Rectangle {
                id: recorder
                Layout.fillWidth: true
                implicitHeight: recorderColumn.implicitHeight + 24
                radius: Math.min(8, theme.radius)
                color: page.recording ? theme.dangerSurface : theme.sunken
                border.color: page.recording ? theme.danger : theme.border
                border.width: page.recording ? 2 : 1
                focus: page.recording
                onActiveFocusChanged: if (!activeFocus && page.recording) page.stopRecording()

                Keys.onPressed: event => {
                    event.accepted = true
                    if (event.isAutoRepeat || !page.recording) return
                    const name = backend.keyName(event.nativeScanCode)
                    if (!name) return
                    page.heldKeys = page.heldKeys.concat([name])
                    page.recordEvent("down", name)
                }
                Keys.onReleased: event => {
                    event.accepted = true
                    if (event.isAutoRepeat || !page.recording) return
                    const name = backend.keyName(event.nativeScanCode)
                    if (!name) return
                    page.heldKeys = page.heldKeys.filter(k => k !== name)
                    page.recordEvent("up", name)
                }

                ColumnLayout {
                    id: recorderColumn
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8
                    RowLayout {
                        spacing: 10
                        ActionButton {
                            text: page.recording ? qsTr("Stop recording") : qsTr("Record")
                            primary: !page.recording
                            danger: page.recording
                            onClicked: page.recording ? page.stopRecording() : page.startRecording()
                        }
                        CheckBox {
                            text: qsTr("Record delays")
                            checked: page.recordDelays
                            enabled: !page.recording
                            onToggled: page.recordDelays = checked
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: page.recording ? theme.dangerText : theme.textMuted
                        text: page.recording
                              ? qsTr("Recording: type on the keyboard, or click in this box with any mouse button. Click Stop when done.")
                              : qsTr("Record adds keys and clicks as you do them, after the steps below.")
                    }
                    Rectangle {
                        visible: page.recording
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        radius: Math.min(6, theme.radius)
                        color: theme.dangerSurface
                        border.color: theme.dangerBorder
                        Label { anchors.centerIn: parent; text: qsTr("Click here to record mouse buttons"); color: theme.dangerText }
                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.AllButtons
                            function name(button) {
                                return button === Qt.LeftButton ? "BTN_LEFT" : button === Qt.RightButton ? "BTN_RIGHT"
                                     : button === Qt.MiddleButton ? "BTN_MIDDLE" : button === Qt.BackButton ? "BTN_SIDE"
                                     : button === Qt.ForwardButton ? "BTN_EXTRA" : ""
                            }
                            onPressed: mouse => { const n = name(mouse.button); if (n) page.recordEvent("down", n); recorder.forceActiveFocus() }
                            onReleased: mouse => { const n = name(mouse.button); if (n) page.recordEvent("up", n) }
                        }
                    }
                }
            }

            // Steps
            Label {
                visible: page.draft && page.draft.steps.length === 0
                color: theme.textFaint
                text: qsTr("No steps yet. Record some, or add them one at a time.")
            }
            Repeater {
                model: page.draft ? page.draft.steps : []
                delegate: RowLayout {
                    id: stepRow
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 8
                    Label { text: String(stepRow.index + 1); color: theme.textFaint; Layout.preferredWidth: 22 }
                    Label {
                        visible: stepRow.modelData.type !== "wait" && stepRow.modelData.type !== "text"
                        text: backend.describeStep(stepRow.modelData)
                        color: theme.textStrong
                        Layout.fillWidth: true
                    }
                    RowLayout {
                        visible: stepRow.modelData.type === "wait"
                        Layout.fillWidth: true
                        Label { text: qsTr("Wait"); color: theme.textStrong }
                        SpinBox {
                            from: 10; to: 60000; stepSize: 10
                            editable: true
                            value: stepRow.modelData.ms || 10
                            onValueModified: page.updateStep(stepRow.index, { type: "wait", ms: value })
                        }
                        Label { text: qsTr("ms"); color: theme.textMuted }
                        Item { Layout.fillWidth: true }
                    }
                    RowLayout {
                        visible: stepRow.modelData.type === "text"
                        Layout.fillWidth: true
                        Label { text: qsTr("Type"); color: theme.textStrong }
                        TextField {
                            Layout.fillWidth: true
                            text: stepRow.modelData.text || ""
                            onTextEdited: page.updateStep(stepRow.index, { type: "text", text: text })
                        }
                    }
                    ToolButton { text: "↑"; enabled: stepRow.index > 0; onClicked: page.moveStep(stepRow.index, -1) }
                    ToolButton { text: "↓"; enabled: stepRow.index < page.draft.steps.length - 1; onClicked: page.moveStep(stepRow.index, 1) }
                    ToolButton { text: "✕"; onClicked: page.removeStep(stepRow.index) }
                }
            }

            RowLayout {
                spacing: 6
                Label { text: qsTr("Add:"); color: theme.textMuted }
                ComboBox {
                    id: addKey
                    Layout.preferredWidth: 200
                    model: backend.commonKeys()
                    displayText: qsTr("Key press…")
                    delegate: ItemDelegate { required property string modelData; width: addKey.width; text: backend.keyLabel(modelData) }
                    onActivated: index => page.addStep({ type: "tap", key: backend.commonKeys()[index] })
                }
                ActionButton { text: qsTr("Wait"); onClicked: page.addStep({ type: "wait", ms: 100 }) }
                ActionButton { text: qsTr("Text"); onClicked: page.addStep({ type: "text", text: "" }) }
                ActionButton { text: qsTr("Scroll up"); onClicked: page.addStep({ type: "wheel", direction: "up", amount: 1 }) }
                ActionButton { text: qsTr("Scroll down"); onClicked: page.addStep({ type: "wheel", direction: "down", amount: 1 }) }
            }

            RowLayout {
                Layout.topMargin: 6
                spacing: 8
                ActionButton {
                    text: qsTr("Save")
                    primary: true
                    enabled: page.dirty && !page.recording
                    onClicked: page.save()
                }
                ActionButton {
                    text: qsTr("Revert")
                    enabled: page.dirty && page.saved !== null
                    onClicked: page.draft = Colors.copy(page.saved)
                }
                Item { Layout.fillWidth: true }
                ActionButton {
                    text: qsTr("Delete macro")
                    visible: page.saved !== null
                    onClicked: deleteDialog.open()
                }
            }
        }
    }

    Item { Layout.preferredHeight: 20 }

    Dialog {
        id: deleteDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("Delete “%1”?").arg(page.saved ? page.saved.name : "")
        standardButtons: Dialog.Cancel | Dialog.Ok
        Label {
            width: 360
            wrapMode: Text.WordWrap
            color: theme.text
            text: qsTr("Buttons that run it go back to their default. Ctrl+Z brings it back.")
        }
        onAccepted: {
            backend.deleteMacro(page.selectedId)
            page.selectedId = backend.macros.length > 0 ? backend.macros[0].id : ""
            page.draft = page.saved ? Colors.copy(page.saved) : null
        }
    }
}
