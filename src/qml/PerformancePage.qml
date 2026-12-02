import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Colors.js" as Colors

PageScroll {
    id: page
    readonly property var dpi: backend.profile.dpi
    readonly property int maxDpi: backend.device.maxDpi > 0 ? backend.device.maxDpi : 35000

    title: qsTr("Performance")
    subtitle: qsTr("Sensitivity stages (cycled by the button under the wheel) and how often the mouse reports.")

    // Sensitivity is felt in ratios, so the sliders are logarithmic: 400 to
    // 800 gets as much travel as 16000 to 32000.
    function toPosition(dpiValue) { return Math.log(dpiValue / 100) / Math.log(maxDpi / 100) }
    function fromPosition(position) { return 100 * Math.pow(maxDpi / 100, position) }

    function setStage(index, x, y) {
        const stages = Colors.copy(dpi.stages)
        const round = v => Math.max(100, Math.min(maxDpi, Math.round(v / 50) * 50))
        stages[index].x = round(x)
        stages[index].y = round(dpi.linked ? x : y)
        backend.set("dpi.stages", stages)
    }

    Card {
        title: qsTr("DPI stages")
        subtitle: qsTr("Pick the stage in use, drag to set its sensitivity. Values snap to 50.")

        Repeater {
            model: page.dpi ? page.dpi.stages : []
            delegate: RowLayout {
                id: stageRow
                required property var modelData
                required property int index
                readonly property bool active: page.dpi.active === index + 1
                Layout.fillWidth: true
                spacing: 12

                RadioButton {
                    checked: stageRow.active
                    onClicked: backend.selectStage(stageRow.index + 1)
                }
                Label {
                    text: qsTr("Stage %1").arg(stageRow.index + 1)
                    color: stageRow.active ? theme.textStrong : theme.text
                    font.weight: stageRow.active ? Font.DemiBold : Font.Normal
                    Layout.preferredWidth: 70
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Slider {
                        Layout.fillWidth: true
                        from: 0; to: 1
                        value: page.toPosition(stageRow.modelData.x)
                        onMoved: page.setStage(stageRow.index, page.fromPosition(value), stageRow.modelData.y)
                    }
                    Slider {
                        visible: !page.dpi.linked
                        Layout.fillWidth: true
                        from: 0; to: 1
                        value: page.toPosition(stageRow.modelData.y)
                        onMoved: page.setStage(stageRow.index, stageRow.modelData.x, page.fromPosition(value))
                    }
                }
                ColumnLayout {
                    spacing: 0
                    SpinBox {
                        from: 100; to: page.maxDpi; stepSize: 50
                        editable: true
                        value: stageRow.modelData.x
                        onValueModified: page.setStage(stageRow.index, value, stageRow.modelData.y)
                        Layout.preferredWidth: 180
                    }
                    SpinBox {
                        visible: !page.dpi.linked
                        from: 100; to: page.maxDpi; stepSize: 50
                        editable: true
                        value: stageRow.modelData.y
                        onValueModified: page.setStage(stageRow.index, stageRow.modelData.x, value)
                        Layout.preferredWidth: 180
                    }
                }
                ToolButton {
                    text: "✕"
                    enabled: page.dpi.stages.length > 1
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Remove stage")
                    onClicked: {
                        const stages = Colors.copy(page.dpi.stages)
                        stages.splice(stageRow.index, 1)
                        backend.set("dpi.stages", stages)
                    }
                }
            }
        }

        RowLayout {
            spacing: 12
            ActionButton {
                text: qsTr("Add stage")
                enabled: page.dpi && page.dpi.stages.length < 5
                onClicked: {
                    const stages = Colors.copy(page.dpi.stages)
                    const last = stages[stages.length - 1]
                    const next = Math.min(page.maxDpi, last.x * 2)
                    stages.push({ x: next, y: page.dpi.linked ? next : Math.min(page.maxDpi, last.y * 2) })
                    backend.set("dpi.stages", stages)
                }
            }
            Switch {
                text: qsTr("Separate X and Y")
                checked: page.dpi ? !page.dpi.linked : false
                onToggled: backend.set("dpi.linked", !checked)
            }
        }
    }

    Card {
        title: qsTr("Polling rate")
        subtitle: qsTr("Higher is smoother and uses more battery. This mouse supports up to 1000 Hz on its own dongle.")
        Segmented {
            model: [{ value: 125, label: "125 Hz" }, { value: 500, label: "500 Hz" }, { value: 1000, label: "1000 Hz" }]
            value: backend.profile.pollRate
            onPicked: value => backend.set("pollRate", value)
        }
    }

    Item { Layout.preferredHeight: 20 }
}
