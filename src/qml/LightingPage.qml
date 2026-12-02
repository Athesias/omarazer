import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

PageScroll {
    id: page
    readonly property var lighting: backend.profile.lighting || ({})
    readonly property var preview: Colors.preview(lighting, theme.accent)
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
                    { value: "accent", label: qsTr("Theme accent") },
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
            color: "#151518"
            border.color: "#232328"

            MouseView {
                anchors.fill: parent
                anchors.margins: 16
                anchors.bottomMargin: 50
                ledColors: page.preview.colors
                rainbow: page.preview.rainbow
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
                visible: page.lighting.mode === "accent"
                title: qsTr("Follows your Omarchy theme")
                subtitle: qsTr("The whole mouse takes the theme's accent color and changes with it.")
                RowLayout {
                    spacing: 12
                    Rectangle { width: 40; height: 40; radius: Math.min(6, theme.radius); color: theme.accent; border.color: "#33333a" }
                    Label { text: String(theme.accent); color: "#c8c8ce"; font.family: "monospace" }
                }
                Switch {
                    text: qsTr("Keep following the theme while OmaRazer is closed")
                    checked: backend.themeHook
                    onToggled: backend.setThemeHook(checked)
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: "#6f6f78"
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
                visible: page.lighting.mode === "spectrum"
                title: qsTr("Spectrum")
                subtitle: qsTr("Every LED cycles through all colors together, run by the mouse itself.")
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
                    ActionButton { text: qsTr("Wheel"); onClicked: page.selected = [0] }
                    ActionButton { text: qsTr("Logo"); onClicked: page.selected = [1] }
                    ActionButton {
                        text: qsTr("Rainbow")
                        onClicked: {
                            const leds = Colors.copy(page.lighting.leds)
                            for (let i = 0; i < 13; ++i)
                                leds[i] = Qt.hsva(i / 13, 1, 1, 1).toString()
                            backend.set("lighting.leds", leds)
                        }
                    }
                }
                ColorPicker {
                    Layout.fillWidth: true
                    color: page.selected.length > 0 && page.lighting.leds ? page.lighting.leds[page.selected[0]] : "#44d17a"
                    onPicked: c => page.paint(c)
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
                                Label { text: modelData.label; color: "#c8c8ce"; Layout.preferredWidth: 110 }
                                Slider {
                                    Layout.fillWidth: true
                                    from: 0; to: 100; stepSize: 1
                                    value: page.lighting[modelData.key] || 0
                                    onMoved: backend.set("lighting." + modelData.key, Math.round(value))
                                }
                                Label {
                                    text: (page.lighting[modelData.key] || 0) + "%"
                                    color: "#8d8d96"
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
