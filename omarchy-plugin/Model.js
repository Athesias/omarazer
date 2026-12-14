.pragma library

// Pure helpers for the OmaRazer bar widget: parsing what `omarazer` and
// `herdr` print, keeping track of which coding agents wait on the user, and
// checking everything that arrives over IPC. Nothing here touches QML, so
// tests/model.test.js runs it under node.

var MaxSessions = 64
var MaxPids = 32

// States an agent reports (see hooks/agent-hook). Only "waiting" means it
// needs the user; "done" does too when the user asked for it.
var States = ["working", "waiting", "done", "end"]

var AgentNames = {
  claude: "Claude Code",
  codex: "Codex",
  agy: "Antigravity",
  antigravity: "Antigravity",
  gemini: "Gemini CLI",
  opencode: "OpenCode",
  cursor: "Cursor",
  copilot: "Copilot",
  grok: "Grok",
  pi: "Pi",
  omp: "Pi"
}

function parseJson(text) {
  try {
    var value = JSON.parse(String(text || "").trim())
    return value !== null && typeof value === "object" && !Array.isArray(value) ? value : null
  } catch (e) {
    return null
  }
}

function boundedString(value, max) {
  return typeof value === "string" ? value.slice(0, max) : ""
}

// `omarazer status --json`, whether it succeeded or not.
function parseStatus(text) {
  var s = parseJson(text)
  if (!s) return null
  var battery = Number(s.battery)
  var scroll = s.scroll === "free" || s.scroll === "tactile" ? s.scroll : ""
  return {
    available: s.ok === true,
    awake: s.ok === true && s.awake === true,
    device: boundedString(s.device, 80),
    battery: isFinite(battery) && battery >= 0 && battery <= 100 ? Math.round(battery) : -1,
    charging: s.charging === true,
    scroll: scroll,
    problem: boundedString(s.problem, 200),
    detail: boundedString(s.detail, 400),
    alert: isColor(s.alert) ? s.alert : ""
  }
}

// "Razer Basilisk V3 Pro 35K (Wireless)" -> "Basilisk V3 Pro 35K"
function shortDeviceName(name) {
  return String(name || "").replace(/[<>&"]/g, "").replace(/^Razer\s+/, "")
    .replace(/\s*\((Wired|Wireless|Receiver)\)\s*$/i, "").trim().slice(0, 60)
}

function isColor(value) {
  return typeof value === "string" && /^#[0-9a-fA-F]{6}$/.test(value)
}

// `omarazer scroll ... --json` or `omarazer alert ... --json`.
function parseResult(text) {
  var r = parseJson(text)
  if (!r || r.ok !== true) return null
  return {
    scroll: r.scroll === "free" || r.scroll === "tactile" ? r.scroll : "",
    alert: isColor(r.alert) ? r.alert : "",
    applied: r.applied === true
  }
}

function needsInput(state, alertOnDone) {
  return state === "waiting" || (alertOnDone === true && state === "done")
}

function agentName(agent) {
  var key = String(agent || "").toLowerCase()
  return AgentNames[key] || (key ? key.charAt(0).toUpperCase() + key.slice(1) : "Agent")
}

function parsePids(csv) {
  var out = []
  var parts = String(csv || "").split(",")
  for (var i = 0; i < parts.length && out.length < MaxPids; i++) {
    var p = parts[i].trim()
    if (/^[0-9]{1,9}$/.test(p) && Number(p) > 1) out.push(Number(p))
  }
  return out
}

// An agent's report over IPC, checked, or null when it isn't one.
function checkReport(agent, session, state) {
  agent = String(agent || "").toLowerCase()
  session = String(session || "")
  state = String(state || "")
  if (!/^[a-z0-9_-]{1,32}$/.test(agent)) return null
  if (!/^[A-Za-z0-9_.:-]{1,128}$/.test(session)) return null
  if (States.indexOf(state) === -1) return null
  return { agent: agent, session: session, state: state }
}

// Records one report. sessions maps "agent:session" to
// {agent, state, pids, source, since}; "end" forgets the session.
function applyReport(sessions, report, pids, now) {
  var key = report.agent + ":" + report.session
  var next = copy(sessions)
  if (report.state === "end") {
    delete next[key]
    return next
  }
  var prev = sessions[key]
  next[key] = {
    agent: report.agent,
    state: report.state,
    pids: pids && pids.length ? pids : (prev ? prev.pids : []),
    source: "hook",
    since: prev && prev.state === report.state ? prev.since : now
  }
  return trim(next)
}

// `herdr agent list` replaces every session herdr reported before. herdr
// says "blocked" when an agent waits on the user and "done" when its turn
// is over.
function applyHerdr(sessions, text, now) {
  var next = {}
  for (var key in sessions)
    if (sessions[key].source !== "herdr") next[key] = sessions[key]
  var parsed = parseJson(text)
  var agents = parsed && parsed.result && parsed.result.agents
  if (!agents || typeof agents.length !== "number") return next
  for (var i = 0; i < agents.length && i < MaxSessions; i++) {
    var a = agents[i]
    if (!a || typeof a !== "object") continue
    var pane = boundedString(a.pane_id, 64)
    var agent = boundedString(a.agent, 32).toLowerCase()
    if (!pane || !/^[a-z0-9_-]{1,32}$/.test(agent)) continue
    var state = a.agent_status === "blocked" ? "waiting"
      : a.agent_status === "working" ? "working"
      : a.agent_status === "done" ? "done" : ""
    if (!state) continue
    var k = "herdr:" + pane
    var prev = sessions[k]
    next[k] = {
      agent: agent,
      state: state,
      pids: [],
      source: "herdr",
      since: prev && prev.state === state && prev.agent === agent ? prev.since : now
    }
  }
  return next
}

// The sessions that need the user right now, oldest first. A session the
// user dismissed stays quiet until its state changes.
function waiting(sessions, dismissed, alertOnDone) {
  var list = []
  for (var key in sessions) {
    var s = sessions[key]
    if (!needsInput(s.state, alertOnDone)) continue
    if (dismissed && dismissed[key] === s.since) continue
    list.push({ key: key, agent: s.agent, state: s.state, since: s.since })
  }
  list.sort(function(a, b) { return a.since - b.since })
  return list
}

// Each distinct agent once, in the order they started waiting.
function waitingNames(list) {
  var names = []
  for (var i = 0; i < list.length; i++) {
    var n = agentName(list[i].agent)
    if (names.indexOf(n) === -1) names.push(n)
  }
  return names
}

function dismissAll(sessions, dismissed, alertOnDone) {
  var next = {}
  var list = waiting(sessions, null, alertOnDone)
  for (var i = 0; i < list.length; i++) next[list[i].key] = list[i].since
  return next
}

// Hook sessions whose process is gone. The first PID is often the short-lived
// shell that ran the hook, so a session lives while either of its first two
// PIDs does.
function dropDead(sessions, alivePids) {
  var next = {}
  for (var key in sessions) {
    var s = sessions[key]
    if (s.source === "hook" && s.pids.length) {
      var alive = false
      for (var i = 0; i < Math.min(2, s.pids.length); i++)
        if (alivePids.indexOf(s.pids[i]) !== -1) alive = true
      if (!alive) continue
    }
    next[key] = s
  }
  return next
}

function hookPids(sessions) {
  var pids = []
  for (var key in sessions) {
    var s = sessions[key]
    if (s.source !== "hook") continue
    for (var i = 0; i < Math.min(2, s.pids.length); i++)
      if (pids.indexOf(s.pids[i]) === -1) pids.push(s.pids[i])
  }
  return pids
}

function copy(o) {
  var c = {}
  for (var k in o) c[k] = o[k]
  return c
}

// Keeps the newest sessions when there are too many.
function trim(sessions) {
  var keys = Object.keys(sessions)
  if (keys.length <= MaxSessions) return sessions
  keys.sort(function(a, b) { return sessions[b].since - sessions[a].since })
  var next = {}
  for (var i = 0; i < MaxSessions; i++) next[keys[i]] = sessions[keys[i]]
  return next
}

// ---------- Low battery ----------

// The levels a draining mouse warns at: every ten points from 40%, then every
// point from 5% down.
var BatteryWarnAt = [40, 30, 20, 10, 5, 4, 3, 2, 1]
var NoWarning = 101

// The lowest warning level the battery is at or below, or NoWarning above 40%.
function batteryStep(level) {
  var step = NoWarning
  for (var i = 0; i < BatteryWarnAt.length; i++) {
    if (level <= BatteryWarnAt[i]) step = BatteryWarnAt[i]
  }
  return step
}

// Whether a reading warrants a warning. `warned` is the step last warned
// about (NoWarning for none) and comes back updated: each step warns once
// on the way down. Charging starts over, and so does a battery that is back
// well above the last warning (charged while nobody was looking), with a
// margin so a reading that wobbles by a point doesn't warn twice.
function batteryWarning(level, charging, warned) {
  warned = Number(warned)
  if (!isFinite(warned)) warned = NoWarning
  if (!(level >= 0 && level <= 100)) return { notify: false, warned: warned }
  if (charging) return { notify: false, warned: NoWarning }
  var step = batteryStep(level)
  if (step < warned) return { notify: true, warned: step }
  if (level >= warned + 5) return { notify: false, warned: step }
  return { notify: false, warned: warned }
}

if (typeof module !== "undefined") {
  module.exports = {
    parseStatus: parseStatus, parseResult: parseResult, shortDeviceName: shortDeviceName,
    needsInput: needsInput, agentName: agentName, parsePids: parsePids, checkReport: checkReport,
    applyReport: applyReport, applyHerdr: applyHerdr, waiting: waiting, waitingNames: waitingNames,
    dismissAll: dismissAll, dropDead: dropDead, hookPids: hookPids, isColor: isColor,
    batteryStep: batteryStep, batteryWarning: batteryWarning, NoWarning: NoWarning
  }
}
