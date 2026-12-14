# OmaRazer in the Omarchy bar

A widget for the [Omarchy](https://omarchy.org) bar that puts your Razer mouse
one click away:

- **Battery**: click the mouse icon for the percentage. The icon turns the
  bar's alert color at 15% or below while not charging. A notification warns
  at 40, 30, 20 and 10%, then at every point from 5% down.
- **Tactile or smooth scrolling**: right-click the icon to switch, or pick one
  in the panel.
- **A red mouse while a coding agent needs you.** When Claude Code asks for
  permission or a question, Codex asks for approval, or any agent running in
  [herdr](https://herdr.dev) is blocked on you, every LED turns red. It goes
  back to your lighting as soon as the agent carries on, or when you click
  **Dismiss**. The red is never saved to a profile.

OpenRazer has a battery notifier of its own, which below 33% repeats every ten
minutes. Turn it off so you only get these warnings: set
`battery_notifier = False` in `~/.config/openrazer/razer.conf`, then
`systemctl --user restart openrazer-daemon`.

It needs `omarazer` itself installed (`bin/install` in this repository) and
the OpenRazer daemon running.

## Install

```sh
omarchy-plugin/install
```

This copies the widget to `~/.config/omarchy/plugins/athesias.omarazer`, puts
it on the bar next to Omarchy's agents widget, and adds a hook to each agent
it finds:

| Agent | Config | Events |
|---|---|---|
| Claude Code | `~/.claude/settings.json` | `Notification` (waiting), `UserPromptSubmit`, `PostToolUse` (working), `Stop` (done), `SessionEnd` |
| Codex | `~/.codex/hooks.json` | `PermissionRequest` (waiting), `UserPromptSubmit`, `PostToolUse` (working), `Stop` (done) |
| Antigravity | `~/.gemini/config/hooks.json` | `PreInvocation` (working), `Stop` (done) |

Each config is backed up once as `*.bak-omarazer` before the first change, and
running the installer again changes nothing. Agents that are already running
pick their hook up the next time they start. `--no-hooks` installs only the
widget; `--uninstall` takes it all out again.

## What counts as "needs input"

| Agent | Turns the mouse red | Back to normal |
|---|---|---|
| Claude Code | a permission prompt or a question | the next tool result, your next prompt, or the end of the turn |
| Codex | an approval request | the next tool result, your next prompt, or the end of the turn |
| Any agent in herdr | herdr sees it blocked on you | herdr sees it move on |
| Antigravity outside herdr | never: Antigravity has no hook for it | |

Claude Code's "waiting for your input" reminder, a minute after a turn ends,
doesn't count. Turn on **Also when an agent finishes** to have every finished
turn light the mouse as well, which covers Antigravity outside herdr too.

After you approve a long command, Claude Code and Codex only report again when
it finishes, so the mouse stays red until then. **Dismiss** turns it back
right away; an agent that asks again turns it red again.

## Settings

In the panel, or in the widget's entry in `~/.config/omarchy/shell.json`:

| Key | Default | |
|---|---|---|
| `agentAlerts` | `true` | Light the mouse while an agent needs input |
| `alertOnDone` | `false` | Also when an agent finishes its turn |
| `alertColor` | `"#ff0000"` | The alert color |
| `batteryWarnings` | `true` | Low battery notifications at 40, 30, 20 and 10%, then every point from 5% |
| `pollSeconds` | `60` | How often to read the battery (every 5 s while the panel is open) |

## From scripts and key bindings

```sh
omarchy-shell athesias.omarazer toggleScroll   # tactile <-> smooth
omarchy-shell athesias.omarazer toggleAlerts   # agent alerts on or off
omarchy-shell athesias.omarazer dismiss        # back to normal lighting
omarchy-shell athesias.omarazer agent <agent> <session> <working|waiting|done|end> [pids]
```

The last one is how agents report; any other tool can report the same way.
`pids` is the agent's process and its parents, comma-separated, so the widget
forgets a session whose process has gone.

The widget only calls `omarazer`, which has the same commands for your own
scripts:

```sh
omarazer scroll toggle          # or tactile, free (smooth)
omarazer alert on "#ff8800"     # any color, until...
omarazer alert off
```

## Tests

```sh
node omarchy-plugin/tests/model.test.js
```
