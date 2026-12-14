// Run: node omarchy-plugin/tests/model.test.js
const fs = require("fs")
const path = require("path")
const assert = require("assert")

const src = fs.readFileSync(path.join(__dirname, "..", "Model.js"), "utf8").replace(/^\.pragma library\s*/, "")
const mod = { exports: {} }
new Function("module", src)(mod)
const M = mod.exports

let failed = 0
function test(name, fn) {
  try { fn(); console.log("ok   " + name) } catch (e) { failed++; console.log("FAIL " + name + "\n     " + e.message) }
}

test("status from a working mouse", () => {
  const s = M.parseStatus('{"ok":true,"awake":true,"battery":43,"charging":false,"device":"Razer Basilisk V3 Pro 35K (Wireless)","scroll":"tactile","alert":null}')
  assert.strictEqual(s.available, true)
  assert.strictEqual(s.awake, true)
  assert.strictEqual(s.battery, 43)
  assert.strictEqual(s.scroll, "tactile")
  assert.strictEqual(s.alert, "")
  assert.strictEqual(M.shortDeviceName(s.device), "Basilisk V3 Pro 35K")
})

test("status when the mouse can't be reached", () => {
  const s = M.parseStatus('{"ok":false,"problem":"OpenRazer isn\'t running","detail":"Start it"}')
  assert.strictEqual(s.available, false)
  assert.strictEqual(s.awake, false)
  assert.strictEqual(s.battery, -1)
  assert.strictEqual(s.problem, "OpenRazer isn't running")
  assert.strictEqual(M.parseStatus("garbage"), null)
  assert.strictEqual(M.parseStatus("[1,2]"), null)
})

test("status values out of range are dropped", () => {
  const s = M.parseStatus('{"ok":true,"awake":true,"battery":900,"scroll":"<b>x</b>","alert":"red"}')
  assert.strictEqual(s.battery, -1)
  assert.strictEqual(s.scroll, "")
  assert.strictEqual(s.alert, "")
})

test("device names lose markup", () => {
  assert.strictEqual(M.shortDeviceName('Razer Viper <b>V3</b> (Wired)'), "Viper bV3/b")
})

test("results of scroll and alert", () => {
  assert.deepStrictEqual(M.parseResult('{"ok":true,"scroll":"free"}'), { scroll: "free", alert: "", applied: false })
  assert.deepStrictEqual(M.parseResult('{"ok":true,"alert":"#ff0000","applied":true}'), { scroll: "", alert: "#ff0000", applied: true })
  assert.strictEqual(M.parseResult('{"ok":false,"error":"asleep"}'), null)
})

test("reports are checked", () => {
  assert.deepStrictEqual(M.checkReport("claude", "abc-123", "waiting"), { agent: "claude", session: "abc-123", state: "waiting" })
  assert.strictEqual(M.checkReport("claude", "abc", "exploded"), null)
  assert.strictEqual(M.checkReport("cl aude", "abc", "waiting"), null)
  assert.strictEqual(M.checkReport("claude", "a b", "waiting"), null)
  assert.strictEqual(M.checkReport("claude", "x".repeat(200), "waiting"), null)
  assert.deepStrictEqual(M.parsePids("123,abc,1,45, 6"), [123, 45, 6])
})

test("an agent waits, works again, and ends", () => {
  let s = {}
  s = M.applyReport(s, M.checkReport("claude", "s1", "working"), [10, 11], 1)
  assert.strictEqual(M.waiting(s, {}, false).length, 0)
  s = M.applyReport(s, M.checkReport("claude", "s1", "waiting"), [10, 11], 2)
  assert.deepStrictEqual(M.waiting(s, {}, false).map(w => w.key), ["claude:s1"])
  s = M.applyReport(s, M.checkReport("claude", "s1", "working"), [], 3)
  assert.strictEqual(M.waiting(s, {}, false).length, 0)
  assert.deepStrictEqual(s["claude:s1"].pids, [10, 11])
  s = M.applyReport(s, M.checkReport("claude", "s1", "done"), [], 4)
  assert.strictEqual(M.waiting(s, {}, false).length, 0)
  assert.strictEqual(M.waiting(s, {}, true).length, 1)
  s = M.applyReport(s, M.checkReport("claude", "s1", "end"), [], 5)
  assert.deepStrictEqual(s, {})
})

test("dismissing lasts until the state changes", () => {
  let s = M.applyReport({}, M.checkReport("codex", "a", "waiting"), [], 1)
  s = M.applyReport(s, M.checkReport("claude", "b", "waiting"), [], 2)
  const d = M.dismissAll(s, {}, false)
  assert.strictEqual(M.waiting(s, d, false).length, 0)
  // Still waiting on the same prompt: still dismissed.
  s = M.applyReport(s, M.checkReport("codex", "a", "waiting"), [], 3)
  assert.strictEqual(M.waiting(s, d, false).length, 0)
  // A new prompt after some work comes back.
  s = M.applyReport(s, M.checkReport("codex", "a", "working"), [], 4)
  s = M.applyReport(s, M.checkReport("codex", "a", "waiting"), [], 5)
  assert.deepStrictEqual(M.waiting(s, d, false).map(w => w.key), ["codex:a"])
})

test("herdr agents replace herdr's earlier ones and keep hook sessions", () => {
  let s = M.applyReport({}, M.checkReport("claude", "h", "waiting"), [5], 1)
  const list = JSON.stringify({ result: { agents: [
    { agent: "agy", agent_status: "blocked", pane_id: "w3:p1" },
    { agent: "codex", agent_status: "working", pane_id: "w1:p2" },
    { agent: "agy", agent_status: "idle", pane_id: "w3:pE" },
    { agent: "bad name", agent_status: "blocked", pane_id: "w9:p9" }
  ] } })
  s = M.applyHerdr(s, list, 10)
  assert.deepStrictEqual(Object.keys(s).sort(), ["claude:h", "herdr:w1:p2", "herdr:w3:p1"])
  assert.deepStrictEqual(M.waitingNames(M.waiting(s, {}, false)), ["Claude Code", "Antigravity"])
  // The blocked agent answered: gone from the waiting list; its since kept stable otherwise.
  const again = M.applyHerdr(s, list, 20)
  assert.strictEqual(again["herdr:w3:p1"].since, 10)
  s = M.applyHerdr(s, '{"result":{"agents":[]}}', 30)
  assert.deepStrictEqual(Object.keys(s), ["claude:h"])
  // herdr not running: its sessions go, hook sessions stay.
  assert.deepStrictEqual(Object.keys(M.applyHerdr(again, "", 40)), ["claude:h"])
})

test("sessions whose agent is gone are dropped", () => {
  let s = M.applyReport({}, M.checkReport("claude", "a", "waiting"), [100, 101, 1], 1)
  s = M.applyReport(s, M.checkReport("claude", "b", "waiting"), [200, 201, 1], 2)
  assert.deepStrictEqual(M.hookPids(s).sort(), [100, 101, 200, 201])
  s = M.dropDead(s, [101])
  assert.deepStrictEqual(Object.keys(s), ["claude:a"])
})

test("agent names", () => {
  assert.strictEqual(M.agentName("agy"), "Antigravity")
  assert.strictEqual(M.agentName("claude"), "Claude Code")
  assert.strictEqual(M.agentName("newbot"), "Newbot")
})

test("battery warns every ten points from 40%, then every point from 5%", () => {
  let warned = M.NoWarning
  const warnedAt = []
  for (let level = 60; level >= 0; level--) {
    const r = M.batteryWarning(level, false, warned)
    warned = r.warned
    if (r.notify) warnedAt.push(level)
  }
  assert.deepStrictEqual(warnedAt, [40, 30, 20, 10, 5, 4, 3, 2, 1])
})

test("battery warns once per step, even when a reading repeats or wobbles", () => {
  let r = M.batteryWarning(35, false, M.NoWarning)
  assert.deepStrictEqual(r, { notify: true, warned: 40 })
  for (const level of [35, 34, 36, 33, 32, 31]) {
    r = M.batteryWarning(level, false, r.warned)
    assert.strictEqual(r.notify, false, "warned again at " + level)
  }
  r = M.batteryWarning(30, false, r.warned)
  assert.deepStrictEqual(r, { notify: true, warned: 30 })
  assert.strictEqual(M.batteryWarning(31, false, 30).notify, false)
  assert.strictEqual(M.batteryWarning(30, false, 30).notify, false)
})

test("a big drop between readings warns once, at the lowest step", () => {
  assert.deepStrictEqual(M.batteryWarning(18, false, 40), { notify: true, warned: 20 })
  assert.deepStrictEqual(M.batteryWarning(3, false, 20), { notify: true, warned: 3 })
})

test("charging starts the battery warnings over", () => {
  assert.deepStrictEqual(M.batteryWarning(12, true, 20), { notify: false, warned: M.NoWarning })
  assert.deepStrictEqual(M.batteryWarning(12, false, M.NoWarning), { notify: true, warned: 20 })
  // Charged while asleep: well above the last warning starts over too.
  assert.deepStrictEqual(M.batteryWarning(80, false, 10), { notify: false, warned: M.NoWarning })
  assert.deepStrictEqual(M.batteryWarning(26, false, 20), { notify: false, warned: 30 })
})

test("no battery warning above 40% or without a reading", () => {
  assert.strictEqual(M.batteryWarning(41, false, M.NoWarning).notify, false)
  assert.deepStrictEqual(M.batteryWarning(-1, false, 20), { notify: false, warned: 20 })
  assert.deepStrictEqual(M.batteryWarning(-1, true, 20), { notify: false, warned: 20 })
  assert.strictEqual(M.batteryWarning(25, false, undefined).notify, true)
})

if (failed) { console.log(failed + " failed"); process.exit(1) }
