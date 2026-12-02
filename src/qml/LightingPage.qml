import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

PageScroll {
    id: page
    readonly property var lighting: backend.profile.lighting || ({})
    readonly property var preview: Colors.preview(lighting, theme)
    property string zone: "underglow"
    property var selected: [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
    property bool identify: false

    title: qsTr("Lighting")
    subtitle: qsTr("13 LEDs: the scroll wheel, the logo, and 11 along the underglow strip.")

    function paint(color) {
        const leds = Colors.copy(lighting.leds)
        for (const i of selected)
            leds[i] = color
        backend.set("lighting.leds", leds)
    }

    Card {
        title: qsTr("Effect")
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: [
                    { value: "static", label: qsTr("Static") },
                    { value: "theme", label: qsTr("Omarchy theme") },
                    { value: "spectrum", label: qsTr("Spectrum") },
                    { value: "wave", label: qsTr("Wave") },
                    { value: "zones", label: qsTr("Zones") },
                    { value: "custom", label: qsTr("Per-LED") },
                    { value: "off", label: qsTr("Off") },
                ]
                delegate: ActionButton {
                    required property var modelData
                    readonly property bool chosen: page.lighting.mode === modelData.value
                    text: modelData.label
                    primary: chosen
                    onClicked: backend.set("lighting.mode", modelData.value)
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 320
            Layout.preferredHeight: 500
            Layout.alignment: Qt.AlignTop
            radius: theme.radius
            color: theme.surface
            border.color: theme.border

            MouseView {
                anchors.fill: parent
                anchors.margins: 16
                anchors.bottomMargin: 50
                ledColors: page.preview.colors
                cycle: page.preview.cycle
                ledsInteractive: page.lighting.mode === "custom" || page.identify
                selectedLeds: page.lighting.mode === "custom" ? page.selected : []
                onLedClicked: (index, modifiers) => {
                    if (page.lighting.mode !== "custom")
                        return
                    if (modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) {
                        const s = page.selected.slice()
                        const at = s.indexOf(index)
                        if (at >= 0) s.splice(at, 1); else s.push(index)
                        page.selected = s
                    } else {
                        page.selected = [index]
                    }
                }
                onLedHovered: index => { if (page.identify) backend.identifyLed(index) }
                onLedExited: if (page.identify) backend.endIdentify()
            }
            Switch {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottomMargin: 6
                text: qsTr("Identify LEDs on hover")
                checked: page.identify
                onToggled: { page.identify = checked; if (!checked) backend.endIdentify() }
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Lights only the LED under the pointer on the real mouse")
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: 16

            Card {
                visible: page.lighting.mode === "static"
                title: qsTr("Color")
                ColorPicker {
                    Layout.fillWidth: true
                    color: page.lighting.color || "#44d17a"
                    onPicked: c => backend.set("lighting.color", c)
                }
            }

            Card {
                visible: page.lighting.mode === "theme"
                title: qsTr("Follows your Omarchy theme")
                subtitle: qsTr("The mouse takes its colors from the current theme and changes with it.")
                Segmented {
                    model: [
                        { value: "accent", label: qsTr("Accent") },
                        { value: "palette", label: qsTr("Palette") },
                        { value: "gradient", label: qsTr("Border gradient") },
                    ]
                    value: page.lighting.themeStyle || "accent"
                    onPicked: value => backend.set("lighting.themeStyle", value)
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: theme.textMuted
                    text: page.lighting.themeStyle === "palette"
                          ? qsTr("The underglow runs through the theme's colors; the logo and wheel take its accent.")
                          : page.lighting.themeStyle === "gradient"
                          ? qsTr("The underglow blends along the theme's active window border; the wheel and logo take its two ends.")
                          : qsTr("Every LED takes the theme's accent color.")
                }
                // What goes on the mouse, LED by LED, wheel and logo first.
                Row {
                    spacing: 4
                    Repeater {
                        model: [1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
                        delegate: Rectangle {
                            required property int modelData
                            required property int index
                            width: 22; height: 22
                            radius: Math.min(4, theme.radius)
                            color: page.preview.colors[modelData] || theme.raised
                            border.color: theme.border
                            Rectangle {
                                visible: index === 1
                                anchors.left: parent.right
                                anchors.leftMargin: 1
                                anchors.verticalCenter: parent.verticalCenter
                                width: 1; height: 14; color: theme.borderStrong
                            }
                        }
                    }
                }
                Switch {
                    text: qsTr("Vivid colors")
                    checked: page.lighting.vivid !== false
                    onToggled: backend.set("lighting.vivid", checked)
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: qsTr("Soft theme colors wash out to white on an LED; this keeps their hue at full strength")
                }
                Switch {
                    text: qsTr("Keep following the theme while OmaRazer is closed")
                    checked: backend.themeHook
                    onToggled: backend.setThemeHook(checked)
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: theme.textFaint
                    font.pixelSize: 12
                    text: qsTr("Adds a small script to ~/.config/omarchy/hooks/theme-set.d that runs “omarazer theme-sync” after each theme change.")
                }
            }

            Card {
                visible: page.lighting.mode === "wave"
                title: qsTr("Direction")
                Segmented {
                    model: [{ value: 1, label: qsTr("Left to right") }, { value: 2, label: qsTr("Right to left") }]
                    value: page.lighting.waveDirection
                    onPicked: value => backend.set("lighting.waveDirection", value)
                }
            }

            Card {
                id: cycle
                readonly property string mode: page.lighting.mode
                readonly property var settings: page.lighting[mode] || ({})
                readonly property bool custom: settings.source === "custom"
                readonly property var colors: settings.colors || []
                property int stop: 0
                readonly property int chosen: Math.min(stop, colors.length - 1)
                visible: mode === "spectrum" || mode === "wave"
                title: qsTr("Colors")

                function setColors(list) {
                    backend.set("lighting." + mode + ".colors", list)
                }

                Segmented {
                    model: [
                        { value: "mouse", label: qsTr("Rainbow, on the mouse") },
                        { value: "custom", label: qsTr("Your colors") },
                    ]
                    value: cycle.settings.source
                    onPicked: value => backend.set("lighting." + cycle.mode + ".source", value)
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: theme.textMuted
                    text: !cycle.custom
                          ? (cycle.mode === "wave"
                             ? qsTr("A rainbow sweeps across the mouse at its built-in speed, run by the mouse itself. Pick “Your colors” to choose the colors and the speed.")
                             : qsTr("Every LED cycles through the rainbow at its built-in speed, run by the mouse itself. Pick “Your colors” to choose the colors and the speed."))
                          : qsTr("OmaRazer plays these colors on the mouse from a small background service, which keeps going after you close the window. It uses a little more battery than the built-in rainbow.")
                }

                // The colors, in the order they come round. Click one to
                // change it.
                Flow {
                    Layout.fillWidth: true
                    visible: cycle.custom
                    spacing: 6
                    Repeater {
                        model: cycle.colors
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 36; height: 36
                            radius: Math.min(6, theme.radius)
                            color: modelData
                            border.color: index === cycle.chosen ? theme.textStrong : theme.border
                            border.width: index === cycle.chosen ? 2 : 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: cycle.stop = parent.index
                            }
                            Rectangle {
                                visible: cycle.colors.length > 2 && index === cycle.chosen
                                anchors.right: parent.right; anchors.top: parent.top
                                anchors.margins: -5
                                width: 16; height: 16; radius: 8
                                color: theme.raised
                                border.color: theme.borderStrong
                                Label { anchors.centerIn: parent; text: "×"; font.pixelSize: 12; color: theme.text }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        const list = cycle.colors.slice()
                                        list.splice(cycle.chosen, 1)
                                        cycle.setColors(list)
                                    }
                                }
                            }
                        }
                    }
                    ActionButton {
                        visible: cycle.colors.length < 8
                        text: "+"
                        implicitWidth: 36
                        leftPadding: 0; rightPadding: 0
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        ToolTip.text: qsTr("Add a color")
                        onClicked: {
                            const list = cycle.colors.slice()
                            list.splice(cycle.chosen + 1, 0, list[cycle.chosen])
                            cycle.setColors(list)
                            cycle.stop = cycle.chosen + 1
                        }
                    }
                }
                ColorPicker {
                    Layout.fillWidth: true
                    visible: cycle.custom && cycle.colors.length > 0
                    color: cycle.colors[cycle.chosen] || "#ff0000"
                    onPicked: c => {
                        const list = cycle.colors.slice()
                        list[cycle.chosen] = c
                        cycle.setColors(list)
                    }
                }
                RowLayout {
                    visible: cycle.custom
                    spacing: 6
                    Label { text: qsTr("Start from:"); color: theme.textMuted }
                    ActionButton { text: qsTr("Rainbow"); onClicked: cycle.setColors(["#ff0000", "#ffff00", "#00ff00", "#00ffff", "#0000ff", "#ff00ff"]) }
                    ActionButton { text: qsTr("Theme colors"); onClicked: cycle.setColors(theme.palette.slice()) }
                    ActionButton {
                        text: qsTr("Theme accent")
                        onClicked: cycle.setColors([String(theme.accent), theme.mix(theme.accent, theme.textStrong, 0.5).toString(),
                                                    String(theme.accent), theme.mix(theme.accent, theme.background, 0.6).toString()])
                    }
                }

                // Speed, on a log scale from one cycle a minute to two a second.
                RowLayout {
                    Layout.fillWidth: true
                    visible: cycle.custom
                    spacing: 12
                    Label { text: qsTr("Speed"); color: theme.text; Layout.preferredWidth: 60 }
                    Label { text: qsTr("Slow"); color: theme.textFaint; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0; to: 1
                        value: Math.log((cycle.settings.seconds || 4) / 60) / Math.log(0.5 / 60)
                        onMoved: {
                            const seconds = 60 * Math.pow(0.5 / 60, value)
                            backend.set("lighting." + cycle.mode + ".seconds", Math.round(seconds * 10) / 10)
                        }
                    }
                    Label { text: qsTr("Fast"); color: theme.textFaint; font.pixelSize: 12 }
                    Label {
                        Layout.preferredWidth: 90
                        horizontalAlignment: Text.AlignRight
                        color: theme.textMuted
                        readonly property real seconds: cycle.settings.seconds || 4
                        text: qsTr("%1 s a cycle").arg(seconds.toLocaleString(Qt.locale(), 'f', seconds < 10 ? 1 : 0))
                    }
                }
            }

            Card {
                visible: page.lighting.mode === "off"
                title: qsTr("Lights off")
                subtitle: qsTr("Saves battery. Everything else keeps working.")
            }

            Card {
                visible: page.lighting.mode === "zones"
                title: qsTr("Zone colors")
                Segmented {
                    model: [{ value: "wheel", label: qsTr("Scroll wheel") }, { value: "logo", label: qsTr("Logo") }, { value: "underglow", label: qsTr("Underglow") }]
                    value: page.zone
                    onPicked: value => page.zone = value
                }
                ColorPicker {
                    Layout.fillWidth: true
                    color: page.lighting.zones ? page.lighting.zones[page.zone] : "#44d17a"
                    onPicked: c => backend.set("lighting.zones." + page.zone, c)
                }
            }

            Card {
                visible: page.lighting.mode === "custom"
                title: qsTr("Per-LED colors")
                subtitle: qsTr("Click an LED on the drawing to select it; Ctrl-click to add more. Then pick a color.")
                RowLayout {
                    spacing: 6
                    ActionButton { text: qsTr("All"); onClicked: page.selected = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12] }
                    ActionButton { text: qsTr("Underglow"); onClicked: page.selected = [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12] }
                    ActionButton { text: qsTr("Wheel"); onClicked: page.selected = [1] }
                    ActionButton { text: qsTr("Logo"); onClicked: page.selected = [0] }
                }
                ColorPicker {
                    Layout.fillWidth: true
                    color: page.selected.length > 0 && page.lighting.leds ? page.lighting.leds[page.selected[0]] : "#44d17a"
                    onPicked: c => page.paint(c)
                }
            }

            Card {
                id: presets
                readonly property var list: backend.lightingPresets.filter(p => p.mode === page.lighting.mode)
                readonly property string typed: presetName.text.trim().toLowerCase()
                readonly property bool replaces: list.some(p => !p.builtin && p.name.toLowerCase() === typed)
                visible: ["static", "theme", "spectrum", "wave", "zones", "custom"].indexOf(page.lighting.mode) >= 0
                title: qsTr("Presets")
                subtitle: list.length === 0
                          ? qsTr("Save what you've set up here to come back to it later.")
                          : qsTr("Click one to use it. Saved presets are shared by every profile.")

                function save() {
                    backend.saveLightingPreset(presetName.text)
                    presetName.text = ""
                    presetName.focus = false
                }

                Flow {
                    Layout.fillWidth: true
                    visible: presets.list.length > 0
                    spacing: 6
                    Repeater {
                        model: presets.list
                        delegate: PresetChip {
                            required property var modelData
                            preset: modelData
                            onPicked: backend.applyLightingPreset(modelData.id)
                            onRemoved: backend.deleteLightingPreset(modelData.id)
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: presetName
                        Layout.fillWidth: true
                        placeholderText: qsTr("New preset name")
                        onAccepted: presets.save()
                    }
                    ActionButton {
                        text: presets.replaces ? qsTr("Update preset") : qsTr("Save as preset")
                        onClicked: presets.save()
                    }
                }
            }

            Card {
                title: qsTr("Brightness")
                GridLayout {
                    columns: 3
                    columnSpacing: 12
                    Layout.fillWidth: true
                    Repeater {
                        model: [
                            { key: "brightness", label: qsTr("Underglow") },
                            { key: "logoBrightness", label: qsTr("Logo") },
                            { key: "wheelBrightness", label: qsTr("Scroll wheel") },
                        ]
                        delegate: Item {
                            required property var modelData
                            Layout.columnSpan: 3
                            Layout.fillWidth: true
                            implicitHeight: row.implicitHeight
                            RowLayout {
                                id: row
                                anchors.fill: parent
                                spacing: 12
                                Label { text: modelData.label; color: theme.text; Layout.preferredWidth: 110 }
                                Slider {
                                    Layout.fillWidth: true
                                    from: 0; to: 100; stepSize: 1
                                    value: page.lighting[modelData.key] || 0
                                    onMoved: backend.set("lighting." + modelData.key, Math.round(value))
                                }
                                Label {
                                    text: (page.lighting[modelData.key] || 0) + "%"
                                    color: theme.textMuted
                                    Layout.preferredWidth: 44
                                    horizontalAlignment: Text.AlignRight
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Item { Layout.preferredHeight: 20 }
}
