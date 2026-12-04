import QtQuick
import Quickshell
import qs.Commons
import qs.Commons as Commons
import qs.Ui
import "Model.js" as Model

// The bar widget: the mouse's battery in the bar, and a panel with the
// scroll wheel mode and the agent alert. Everything it shows and does lives
// in Service.qml, shared by the widget on every bar.
//
// Left click opens the panel; right click switches the scroll wheel between
// tactile and smooth.
Panel {
  id: root
  moduleName: "athesias.omarazer"
  // The service owns the IPC target; one per shell, not one per bar.
  manageIpc: false

  Commons.Translations { id: strings; directory: Qt.resolvedUrl("i18n") }

  property int _serviceTick: 0
  readonly property var service: {
    var _ = _serviceTick
    return bar && bar.shell && typeof bar.shell.serviceFor === "function" ? bar.shell.serviceFor(moduleName) : null
  }

  Timer {
    interval: 100
    running: root.service === null && root._serviceTick < 50
    repeat: true
    onTriggered: root._serviceTick++
  }

  // Every widget hands the service the same settings and counts itself in,
  // so the mouse stops changing color once the widget is off every bar.
  property var _attached: null
  function attach() {
    if (_attached === service) return
    if (_attached) _attached.detach()
    _attached = service
    if (service) {
      service.settings = root.settings
      service.attach()
    }
  }
  onSettingsChanged: if (service) service.settings = root.settings

  property bool _openSent: false
  property var _openService: null
  function syncOpen() {
    if (_openSent && _openService && (!opened || _openService !== service)) {
      _openService.setPanelOpen(false)
      _openSent = false
      _openService = null
    }
    if (opened && !_openSent && service) {
      service.setPanelOpen(true)
      _openSent = true
      _openService = service
    }
  }
  onServiceChanged: {
    attach()
    syncOpen()
  }
  onOpenedChanged: {
    syncOpen()
    if (opened) {
      cursorActive = false
      cursorRow = 0
    }
  }
  Component.onDestruction: {
    if (_openSent && _openService) _openService.setPanelOpen(false)
    if (_attached) _attached.detach()
  }

  readonly property bool ready: !!(service && service.loaded)
  readonly property bool available: ready && service.available
  readonly property int battery: ready ? service.battery : -1
  readonly property bool alerting: !!(service && service.alerting)
  readonly property bool lowBattery: battery >= 0 && battery <= 15 && !(service && service.charging)
  readonly property string deviceName: ready && service.device ? Model.shortDeviceName(service.device) : strings.t("mouse")

  readonly property string batteryText: battery >= 0 ? Commons.I18n.formatNumber(battery) + "%" : "—"
  readonly property string statusText: {
    if (!ready) return strings.t("status.checking")
    if (!service.available) return service.problem || strings.t("status.away")
    if (!service.awake) return strings.t("status.asleep")
    if (service.charging) return strings.t("status.charging")
    return strings.t("status.onBattery")
  }

  readonly property string waitingText: {
    if (!service || service.waitingList.length === 0) return strings.t("agents.nobody")
    var names = service.waitingNames
    return names.length === 1
      ? strings.t("agents.oneWaiting").arg(names[0])
      : strings.tn("agents.manyWaiting", service.waitingList.length).arg(Commons.I18n.formatNumber(service.waitingList.length))
  }

  readonly property string tooltip: {
    var lines = [deviceName + " · " + batteryText]
    if (service && service.scroll) lines.push(service.scroll === "free" ? strings.t("scroll.smooth") : strings.t("scroll.tactile"))
    if (alerting) lines.push(waitingText)
    return lines.join("\n")
  }

  // ---------- Keyboard cursor: one row at a time ----------

  property bool cursorActive: false
  property int cursorRow: 0
  readonly property var rows: {
    var r = ["scroll", "alerts", "done"]
    if (service && service.waitingList.length > 0) r.push("dismiss")
    r.push("open")
    return r
  }
  function row(name) { return cursorActive && rows[cursorRow] === name }
  function moveCursor(dx, dy) {
    if (!cursorActive) { cursorActive = true; return }
    if (dy !== 0) cursorRow = Math.max(0, Math.min(rows.length - 1, cursorRow + dy))
    else if (dx !== 0 && rows[cursorRow] === "scroll" && service) service.setScroll(dx > 0 ? "free" : "tactile")
  }
  function activateRow() {
    if (!cursorActive || !service) return
    var name = rows[cursorRow]
    if (name === "scroll") service.toggleScroll()
    else if (name === "alerts") service.updateSetting("agentAlerts", !service.alertsEnabled)
    else if (name === "done") service.updateSetting("alertOnDone", !service.alertOnDone)
    else if (name === "dismiss") service.dismiss()
    else if (name === "open") { service.openApp(); close() }
  }

  implicitWidth: button.implicitWidth
  implicitHeight: button.implicitHeight

  BarIconButton {
    id: button
    anchors.fill: parent
    bar: root.bar
    // nf-md-mouse
    text: "\uDB80\uDF7D"
    active: root.alerting || root.lowBattery
    dimmed: root.ready && !root.available
    tooltipText: root.tooltip
    onPressed: function(b) {
      if (b === Qt.RightButton) { if (root.service) root.service.toggleScroll() }
      else root.toggle()
    }

    SequentialAnimation on opacity {
      running: root.alerting && !Style.reduceMotion
      loops: Animation.Infinite
      alwaysRunToEnd: true
      NumberAnimation { from: 1.0; to: 0.45; duration: Style.duration(900); easing.type: Easing.InOutSine }
      NumberAnimation { from: 0.45; to: 1.0; duration: Style.duration(900); easing.type: Easing.InOutSine }
    }
  }

  KeyboardPanel {
    id: panel
    anchorItem: button
    owner: root
    bar: root.bar
    open: root.opened
    focusTarget: panel.loadedContent
    contentWidth: panel.fittedContentWidth(Style.space(380))
    contentHeight: panel.fittedContentHeight(panel.loadedContentHeight)

    content: PanelKeyCatcher {
      anchors.fill: parent
      implicitHeight: column.implicitHeight
      onMoveRequested: function(dx, dy) { root.moveCursor(dx, dy) }
      onActivateRequested: root.activateRow()
      onCloseRequested: root.close()
      onTabRequested: function(direction) { root.switchPanel(direction) }

      Column {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: Style.space(14)

        // ---------- Hero: mouse · name/status · battery ----------
        Item {
          width: parent.width
          implicitHeight: Math.max(heroIcon.implicitHeight, heroLabels.implicitHeight, heroPercent.implicitHeight)

          Text {
            id: heroIcon
            textFormat: Text.PlainText
            text: "\uDB80\uDF7D"
            color: root.alerting ? root.bar.urgent : root.bar.foreground
            font.family: root.bar.fontFamily
            font.pixelSize: Style.font.display
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            Behavior on color { ColorAnimation { duration: Style.duration(200) } }
          }

          Column {
            id: heroLabels
            anchors.left: heroIcon.right
            anchors.leftMargin: Style.space(14)
            anchors.right: heroPercent.left
            anchors.rightMargin: Style.space(10)
            anchors.verticalCenter: parent.verticalCenter
            spacing: Style.space(2)

            Text {
              width: parent.width
              textFormat: Text.PlainText
              text: root.deviceName
              color: root.bar.foreground
              font.family: root.bar.fontFamily
              font.pixelSize: Style.font.title
              font.bold: true
              elide: Text.ElideRight
            }

            Text {
              width: parent.width
              textFormat: Text.PlainText
              text: root.statusText.toUpperCase()
              color: Qt.darker(root.bar.foreground, 1.4)
              font.family: root.bar.fontFamily
              font.pixelSize: Style.font.caption
              font.bold: true
              font.letterSpacing: 1.2
              elide: Text.ElideRight
            }
          }

          Text {
            id: heroPercent
            textFormat: Text.PlainText
            text: root.batteryText
            color: root.lowBattery ? root.bar.urgent : root.bar.foreground
            font.family: root.bar.fontFamily
            font.pixelSize: Style.font.displayLarge
            font.bold: true
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
          }
        }

        // ---------- Battery bar ----------
        Item {
          visible: root.battery >= 0
          width: parent.width
          implicitHeight: Style.space(8)

          Rectangle {
            id: track
            anchors.fill: parent
            radius: height / 2
            color: Qt.rgba(root.bar.foreground.r, root.bar.foreground.g, root.bar.foreground.b, 0.12)
          }

          Rectangle {
            anchors.left: track.left
            anchors.verticalCenter: track.verticalCenter
            height: track.height
            radius: track.radius
            color: root.lowBattery ? root.bar.urgent : root.bar.foreground
            width: Math.max(track.height, track.width * Math.max(0, root.battery) / 100)
            Behavior on width { NumberAnimation { duration: Style.duration(240); easing.type: Easing.OutCubic } }
          }
        }

        // A problem the mouse has, and how to fix it.
        Text {
          visible: root.ready && !root.available && !!root.service.problemDetail
          width: parent.width
          textFormat: Text.PlainText
          text: root.ready ? root.service.problemDetail : ""
          wrapMode: Text.Wrap
          color: root.bar.foreground
          opacity: 0.7
          font.family: root.bar.fontFamily
          font.pixelSize: Style.font.bodySmall
        }

        PanelSeparator { foreground: root.bar.foreground }

        // ---------- Scroll wheel ----------
        Column {
          width: parent.width
          spacing: Style.space(10)

          PanelSectionHeader {
            text: strings.t("scroll.header")
            foreground: root.bar.foreground
            fontFamily: root.bar.fontFamily
          }

          ButtonGroup {
            width: parent.width
            enabled: root.available && !!root.service && !root.service.scrollBusy
            opacity: enabled ? 1 : 0.5
            focusable: false
            foreground: root.bar.foreground
            fontFamily: root.bar.fontFamily
            fontSize: Style.font.bodySmall
            options: [
              { value: "tactile", label: strings.t("scroll.tactile") },
              { value: "free", label: strings.t("scroll.smooth") }
            ]
            value: root.service ? root.service.scroll : ""
            cursorIndex: root.row("scroll") ? (value === "free" ? 1 : 0) : -1
            onChanged: function(v) { if (root.service) root.service.setScroll(v) }
          }
        }

        PanelSeparator { foreground: root.bar.foreground }

        // ---------- Agents ----------
        Column {
          width: parent.width
          spacing: Style.space(10)

          PanelSectionHeader {
            text: strings.t("agents.header")
            foreground: root.bar.foreground
            fontFamily: root.bar.fontFamily
          }

          Toggle {
            width: parent.width
            label: strings.t("agents.alerts")
            description: root.waitingText
            checked: !!(root.service && root.service.alertsEnabled)
            hasCursor: root.row("alerts")
            foreground: root.bar.foreground
            fontFamily: root.bar.fontFamily
            onClicked: if (root.service) root.service.updateSetting("agentAlerts", !root.service.alertsEnabled)
            onHovered: function(h) { if (h) { root.cursorActive = true; root.cursorRow = root.rows.indexOf("alerts") } }
          }

          Toggle {
            width: parent.width
            label: strings.t("agents.done")
            description: strings.t("agents.doneDescription")
            checked: !!(root.service && root.service.alertOnDone)
            hasCursor: root.row("done")
            foreground: root.bar.foreground
            fontFamily: root.bar.fontFamily
            onClicked: if (root.service) root.service.updateSetting("alertOnDone", !root.service.alertOnDone)
            onHovered: function(h) { if (h) { root.cursorActive = true; root.cursorRow = root.rows.indexOf("done") } }
          }

          Row {
            width: parent.width
            spacing: Style.space(6)
            readonly property bool showDismiss: root.rows.indexOf("dismiss") !== -1
            readonly property real cell: showDismiss ? (width - spacing) / 2 : width

            Button {
              visible: parent.showDismiss
              width: parent.cell
              text: strings.t("agents.dismiss")
              tooltipText: strings.t("agents.dismissTooltip")
              fontSize: Style.font.bodySmall
              foreground: root.bar.foreground
              fontFamily: root.bar.fontFamily
              bordered: true
              hasCursor: root.row("dismiss")
              onClicked: if (root.service) root.service.dismiss()
              onHovered: function(h) { if (h) { root.cursorActive = true; root.cursorRow = root.rows.indexOf("dismiss") } }
            }

            Button {
              width: parent.cell
              text: strings.t("open")
              fontSize: Style.font.bodySmall
              foreground: root.bar.foreground
              fontFamily: root.bar.fontFamily
              bordered: true
              hasCursor: root.row("open")
              onClicked: { if (root.service) root.service.openApp(); root.close() }
              onHovered: function(h) { if (h) { root.cursorActive = true; root.cursorRow = root.rows.indexOf("open") } }
            }
          }
        }
      }
    }
  }
}
