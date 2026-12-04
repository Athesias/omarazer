# Command line

`omarazer` with no arguments (or `omarazer open`) opens the window. With a
command, it does that one thing and exits, which is handy for scripts and
key bindings.

Every command (except `preset` and `service`) also takes `--json`, which
prints one line of JSON instead of text. On failure, `--json` prints
`{"ok": false, "error": "..."}` to stderr. Commands exit with `0` on success
and `1` on failure.

Changes made from the command line are saved to `config.json`, just like
changes in the window, and an open window picks them up straight away.

- [status](#status)
- [apply](#apply)
- [profile](#profile)
- [dpi](#dpi)
- [lighting](#lighting)
- [scroll](#scroll)
- [alert](#alert)
- [theme-sync](#theme-sync)
- [preset](#preset)
- [service](#service)
- [skill install](#skill-install)
- [Using it from Hyprland](#using-it-from-hyprland)

## status

```sh
omarazer status [--json]
```

```
Razer Basilisk V3 Pro 35K (Wired)
  Battery   82% (charging)
  DPI       800 x 800 (stage 2)
  Polling   1000 Hz
  Profile   Default
  Lighting  theme
```

With `--json`:

```json
{"ok": true, "device": "Razer Basilisk V3 Pro 35K (Wired)", "awake": true,
 "serial": "XX0000000000000", "firmware": "v2.50", "battery": 82, "charging": true,
 "dpi": [800, 800], "stage": 2, "stages": [{"x": 400, "y": 400}, ...],
 "pollRate": 1000, "profile": "Default", "profiles": ["Default"],
 "lighting": "theme", "remapper": "active", "scroll": "tactile", "alert": null}
```

When OmaRazer can't reach the mouse, `ok` is `false` and `problem` and
`detail` say why (the same message as the banner in the window). When the
mouse is asleep, the text output says so and the JSON has `"awake": false`.
`remapper` is input-remapper's state: `idle`, `applying`, `active`, `stopped`
or `error`. `scroll` is the wheel's mode as the mouse has it (`tactile` or
`free`; only while it's awake), and `alert` the color of an
[alert](#alert), or `null`.

## apply

```sh
omarazer apply [--wait SECONDS]
```

Puts the whole active profile on the mouse (DPI, polling, lighting, scroll,
power, driver mode) and writes and loads the input-remapper preset.

`--wait SECONDS` first waits up to that long for the mouse to wake, checking
every two seconds. The login entry installed with the package runs
`omarazer apply --wait 900`, because at login a wireless mouse is often still
asleep.

## profile

```sh
omarazer profile             # list; * marks the active one
omarazer profile Gaming      # switch to "Gaming" and apply it
omarazer profile Late night  # names with spaces work without quotes
```

## dpi

```sh
omarazer dpi 3      # stage 3
omarazer dpi next   # next stage, wrapping around
omarazer dpi prev   # previous stage
```

Prints `Stage 3: 1600 DPI`.

## lighting

```sh
omarazer lighting static "#44d17a"
omarazer lighting off

omarazer lighting theme              # follow the Omarchy theme, current style
omarazer lighting theme accent       # or palette, or gradient

omarazer lighting spectrum           # spectrum with its current colors
omarazer lighting spectrum rainbow   # the mouse's own rainbow
omarazer lighting wave "#ff3fb4,#8a3ffc,#00e5ff"     # 2 to 8 colors
omarazer lighting wave "#ff3fb4,#8a3ffc,#00e5ff" 3   # and 3 s a cycle (0.5 to 60)

omarazer lighting preset             # list presets; * marks the one in use
omarazer lighting preset Aurora      # apply one (any effect, case doesn't matter)
```

Colors can be anything Qt understands: `#rrggbb`, `#rgb`, or names such as
`red`. Zones and per-LED colors are set in the window, or with presets.

## scroll

```sh
omarazer scroll            # show the mode: tactile or free
omarazer scroll toggle     # switch between them
omarazer scroll tactile    # notched
omarazer scroll free       # free spin; "smooth" works too
```

Saved in the active profile, and set on the mouse even when the profile
already says so, because the mouse's own scroll-mode button changes the mode
without telling anyone. `omarazer scroll` reads the mode from the mouse.

## alert

```sh
omarazer alert                  # "Alert: #ff0000" or "No alert"
omarazer alert on               # every LED red, at full brightness
omarazer alert on "#ff8800"     # or any color
omarazer alert off              # back to the profile's lighting
```

An alert takes the whole mouse over until it's turned off, without touching
the profile: it lives in `$XDG_RUNTIME_DIR/omarazer/alert`, so it's gone after
you log out. While it's on, everything that lights the mouse shows the alert
instead: the window, `omarazer lighting`, theme changes, and the lighting
service, which pauses a custom spectrum or wave and picks it up again after.

The alert is kept even while the mouse sleeps. With `--json`, `applied` says
whether the mouse shows it yet; if it's `false`, run the same command again
once the mouse is awake. The [bar widget](../omarchy-plugin/README.md) uses
this to turn the mouse red while a coding agent waits for you.

## theme-sync

```sh
omarazer theme-sync
```

Re-applies the lighting if it follows the Omarchy theme, and does nothing
otherwise. The optional theme hook
(`~/.config/omarchy/hooks/theme-set.d/omarazer`) runs this after every theme
change.

## preset

```sh
omarazer preset          # indented
omarazer preset --json   # one line
```

Prints the input-remapper mappings the active profile's buttons, Hypershift
actions and macros turn into: exactly what OmaRazer writes to
`~/.config/input-remapper-2/presets/<mouse>/OmaRazer.json`. Useful for
checking a remap, and for bug reports.

## service

```sh
omarazer service [--lighting JSON] [--driver-mode]
```

The background service that plays spectrum and wave with your own colors and
puts the mouse back in driver mode after it sleeps. OmaRazer starts and stops
it by itself, so you don't need to run it. It registers on the session bus as
`dev.omarazer.Lighting` (object `/dev/omarazer/Lighting`), with these methods:

| Method | Does |
|---|---|
| `Play(s lighting)` | Plays the lighting (the profile's `lighting` object as JSON), or stops if it isn't a custom cycle |
| `Stop()` | Stops the animation; exits unless it's keeping driver mode |
| `Hold(b on)` | Pauses frames while the window identifies an LED |
| `KeepDriverMode(b on)` | Puts the mouse back in driver mode after each wake; exits when off and nothing else is playing |

Without arguments it reads the active profile from `config.json`. If the
service is already running, a second `omarazer service` hands it the work and
exits.

## skill install

```sh
omarazer skill install
```

Installs an agent skill to `~/.claude/skills/omarazer/SKILL.md`, so coding
agents such as Claude Code know how to read and change your mouse settings
through this command line and `config.json`.

## Using it from Hyprland

In Omarchy, key bindings go in `~/.config/hypr/bindings.lua`:

```lua
o.bind("SUPER + ALT + G", "Gaming profile", "omarazer profile Gaming")
o.bind("SUPER + ALT + W", "Work profile", "omarazer profile Work")
o.bind("SUPER + ALT + D", "Next DPI stage", "omarazer dpi next")
o.bind("SUPER + ALT + L", "Mouse lights off", "omarazer lighting off")
```

Check the keys are free first with `omarchy menu keybindings --print`.
