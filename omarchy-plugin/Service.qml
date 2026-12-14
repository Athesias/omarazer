import QtQuick
import Quickshell
import Quickshell.Io
import qs.Commons
import "Model.js" as Model

// One per shell, however many bars show the widget: reads the mouse through
// the `omarazer` command line, keeps track of which coding agents wait on the
// user, and turns the mouse red while any does (`omarazer alert`). Warns as
// the battery runs down: at 40, 30, 20 and 10%, then at every point from 5%.
//
// Agents report over IPC from their hooks (hooks/agent-hook):
//   omarchy-shell athesias.omarazer agent <agent> <session> <state> <pids>
// and agents running inside herdr are read from `herdr agent list` as well.
Item {
  id: root

  property var shell: null
  property var manifest: null

  // The bar entry's settings, handed over by the widget (Panel.qml). Until a
  // widget is on a bar, the service only listens and never lights the mouse.
  property var settings: ({})
  property int widgets: 0
  readonly property bool configured: widgets > 0

  readonly property string pluginId: (manifest && manifest.id) || "athesias.omarazer"
  readonly property bool alertsEnabled: setting("agentAlerts", true) === true
  readonly property bool alertOnDone: setting("alertOnDone", false) === true
  readonly property string alertColor: Model.isColor(setting("alertColor", "")) ? setting("alertColor", "") : "#ff0000"
  readonly property bool batteryWarnings: setting("batteryWarnings", true) === true
  readonly property int pollSeconds: Math.max(15, Math.min(600, Number(setting("pollSeconds", 60)) || 60))

  // The mouse, from the last `omarazer status --json`.
  property bool loaded: false
  property bool available: false
  property bool awake: false
  property string device: ""
  property int battery: -1
  property bool charging: false
  property string scroll: ""
  property string problem: ""
  property string problemDetail: ""
  property bool scrollBusy: false

  // Agents: "agent:session" -> {agent, state, pids, source, since}.
  property var sessions: ({})
  property var dismissed: ({})
  readonly property var waitingList: Model.waiting(sessions, dismissed, alertOnDone)
  readonly property var waitingNames: Model.waitingNames(waitingList)
  readonly property bool alerting: configured && alertsEnabled && waitingList.length > 0

  // The alert as the mouse shows it: "" for none, a color, or "unknown"
  // before the first check.
  property string shownAlert: "unknown"
  property bool alertApplied: true
  property string alertTarget: ""
  property bool alertPending: false

  // Panels open on any bar poll more often.
  property int openPanels: 0
  property bool herdrInstalled: false

  function setting(name, fallback) {
    var value = settings ? settings[name] : undefined
    return value === undefined || value === null ? fallback : value
  }

  function updateSetting(name, value) {
    var next = Object.assign({}, settings || {})
    next[name] = value
    settings = next
    if (shell && typeof shell.updateEntryInline === "function") shell.updateEntryInline(pluginId, next)
  }

  function attach() { widgets++ }
  function detach() { widgets = Math.max(0, widgets - 1) }

  function setPanelOpen(open) {
    openPanels = Math.max(0, openPanels + (open ? 1 : -1))
    if (open) refresh()
  }

  // ---------- The mouse ----------

  function refresh() {
    if (!statusProc.running) statusProc.running = true
  }

  function applyStatus(text) {
    var s = Model.parseStatus(text)
    if (!s) return
    loaded = true
    available = s.available
    awake = s.awake
    if (s.device) device = s.device
    // Asleep, the mouse can't say; keep the last reading.
    if (s.awake && s.battery >= 0) battery = s.battery
    if (s.awake) charging = s.charging
    if (s.awake && s.battery >= 0) checkBattery(s.battery, s.charging)
    if (s.scroll) scroll = s.scroll
    problem = s.problem
    problemDetail = s.detail
    if (!alertApplied && awake) syncAlert()
  }

  function setScroll(mode) {
    if (scrollBusy || !available) return
    scrollBusy = true
    scrollProc.command = ["omarazer", "scroll", mode, "--json"]
    scrollProc.running = true
  }

  function toggleScroll() {
    setScroll(scroll === "free" ? "tactile" : "free")
  }

  function openApp() {
    Quickshell.execDetached(["omarchy-launch-or-focus", "omarazer", "uwsm-app -- omarazer"])
  }

  // ---------- Low battery ----------

  Translations { id: strings; directory: Qt.resolvedUrl("i18n") }

  // The step last warned about, kept across shell reloads so a reload
  // doesn't warn again.
  PersistentProperties {
    id: persisted
    reloadableId: "athesias.omarazer-battery"
    property int batteryWarned: Model.NoWarning
  }

  // Waits for a widget's settings, so warnings turned off stay off at startup.
  function checkBattery(level, charging) {
    if (!configured) return
    var r = Model.batteryWarning(level, charging, persisted.batteryWarned)
    persisted.batteryWarned = r.warned
    if (r.notify && batteryWarnings) warnBattery(level)
  }

  function warnBattery(level) {
    var critical = level <= 5
    var percent = I18n.formatNumber(level) + "%"
    Quickshell.execDetached([
      "notify-send", "-a", "OmaRazer",
      "-i", critical ? "battery-caution" : "battery-low",
      "-u", critical ? "critical" : "normal",
      device ? Model.shortDeviceName(device) : strings.t("mouse"),
      strings.t(critical ? "battery.critical" : "battery.low").arg(percent)
    ])
  }

  Process {
    id: statusProc
    command: ["omarazer", "status", "--json"]
    stdout: StdioCollector { waitForEnd: true; onStreamFinished: root.applyStatus(text) }
  }

  Process {
    id: scrollProc
    stdout: StdioCollector {
      waitForEnd: true
      onStreamFinished: {
        var r = Model.parseResult(text)
        if (r && r.scroll) root.scroll = r.scroll
      }
    }
    onExited: {
      root.scrollBusy = false
      root.refresh()
    }
  }

  Timer {
    interval: root.openPanels > 0 ? 5000 : root.pollSeconds * 1000
    running: true
    repeat: true
    triggeredOnStart: true
    onTriggered: root.refresh()
  }

  // ---------- The alert ----------

  function syncAlert() {
    if (shownAlert === "unknown") return
    if (alertProc.running) {
      alertPending = true
      return
    }
    var want = alerting ? alertColor : ""
    if (want === shownAlert && alertApplied) return
    alertTarget = want
    alertProc.command = want ? ["omarazer", "alert", "on", want, "--json"] : ["omarazer", "alert", "off", "--json"]
    alertProc.running = true
  }

  onAlertingChanged: syncAlert()
  onAlertColorChanged: syncAlert()

  // What the mouse shows at startup: a shell restart mid-alert would
  // otherwise leave it red with nobody waiting.
  Process {
    id: alertCheck
    running: true
    command: ["omarazer", "alert", "--json"]
    stdout: StdioCollector {
      waitForEnd: true
      onStreamFinished: {
        var r = Model.parseResult(text)
        root.shownAlert = r ? r.alert : ""
        root.alertApplied = true
        root.syncAlert()
      }
    }
  }

  Process {
    id: alertProc
    stdout: StdioCollector {
      waitForEnd: true
      onStreamFinished: {
        var r = Model.parseResult(text)
        root.shownAlert = r ? root.alertTarget : root.shownAlert
        // Asleep or away: the mouse shows it once it's applied again.
        root.alertApplied = !!(r && r.applied)
      }
    }
    onExited: {
      if (root.alertPending) {
        root.alertPending = false
        Qt.callLater(root.syncAlert)
      }
    }
  }

  // A mouse that was asleep gets the alert (or loses it) once it wakes.
  Timer {
    interval: 5000
    running: !root.alertApplied
    repeat: true
    onTriggered: root.syncAlert()
  }

  // ---------- Agents ----------

  function report(agent, session, state, pidsCsv) {
    var r = Model.checkReport(agent, session, state)
    if (!r) return
    sessions = Model.applyReport(sessions, r, Model.parsePids(pidsCsv), Date.now())
  }

  function dismiss() {
    dismissed = Model.dismissAll(sessions, dismissed, alertOnDone)
  }

  ShellIpc {
    target: "athesias.omarazer"

    function agent(agent: string, session: string, state: string, pids: string): void {
      root.report(agent, session, state, pids)
    }
    function dismiss(): void { root.dismiss() }
    function toggleScroll(): void { root.toggleScroll() }
    function toggleAlerts(): void { root.updateSetting("agentAlerts", !root.alertsEnabled) }
    function refresh(): void { root.refresh() }
  }

  // Agents in herdr: it reads their screens, so it sees a waiting
  // Antigravity too, which has no hook for that.
  Process {
    running: true
    command: ["sh", "-c", "command -v herdr"]
    onExited: function(code) { root.herdrInstalled = code === 0 }
  }

  Process {
    id: herdrProc
    command: ["herdr", "agent", "list"]
    stdout: StdioCollector {
      waitForEnd: true
      onStreamFinished: root.sessions = Model.applyHerdr(root.sessions, text, Date.now())
    }
  }

  Timer {
    interval: 2000
    running: root.herdrInstalled && root.configured && root.alertsEnabled
    repeat: true
    triggeredOnStart: true
    onTriggered: if (!herdrProc.running) herdrProc.running = true
  }

  // Forget agents whose process ended without saying so.
  Process {
    id: aliveProc
    stdout: StdioCollector {
      waitForEnd: true
      onStreamFinished: {
        var alive = Model.parsePids(String(text || "").trim().split(/\s+/).join(","))
        root.sessions = Model.dropDead(root.sessions, alive)
      }
    }
  }

  Timer {
    interval: 30000
    running: true
    repeat: true
    onTriggered: {
      var pids = Model.hookPids(root.sessions)
      if (pids.length === 0 || aliveProc.running) return
      aliveProc.command = ["sh", "-c", "for p; do [ -d /proc/$p ] && echo $p; done; exit 0", "sh"].concat(pids.map(String))
      aliveProc.running = true
    }
  }
}
