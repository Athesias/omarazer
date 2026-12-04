---
name: omarazer
description: Control a Razer Basilisk V3 Pro 35K through OmaRazer's command line - DPI stages, lighting, profiles, battery status, and the input-remapper preset its buttons and macros produce. Use when asked about the Razer mouse, its DPI, RGB lighting, battery, profiles, or button remaps.
---

# OmaRazer

OmaRazer manages a Razer Basilisk V3 Pro 35K on Linux. Lighting, DPI,
polling, power and scroll settings go through the OpenRazer daemon
(`org.razer` on the session bus); button remaps and macros are written as an
input-remapper preset named `OmaRazer` and injected by input-remapper.

Settings live in `~/.config/omarazer/config.json`: named profiles plus the
macros they share. A running OmaRazer window picks up changes made from the
command line.

## Commands

Every command takes `--json`, exits 0 on success and 1 on failure, and prints
errors on stderr.

```sh
omarazer status --json          # battery, DPI, stage, polling, profile; "awake": false when asleep
omarazer apply                  # push the active profile to the mouse and input-remapper
omarazer apply --wait 60        # same, waiting up to 60 s for a sleeping mouse to wake
omarazer profile                # list profiles (* marks the active one)
omarazer profile "Gaming"       # switch profile and apply it
omarazer dpi 3                  # switch to DPI stage 3; also: next, prev
omarazer lighting static "#ff3fb4"
omarazer lighting spectrum      # also: wave, off
omarazer lighting theme palette # follow the Omarchy theme: accent, palette or gradient
omarazer lighting wave "#ff3fb4,#8a3ffc,#00e5ff" 3   # 2-8 colors, seconds per cycle (0.5-60)
omarazer lighting spectrum rainbow                    # the mouse's own rainbow again
omarazer lighting preset        # list lighting presets (* marks the one in use)
omarazer lighting preset "Ocean" # apply a preset by name
omarazer scroll toggle          # tactile <-> free spin; also: tactile, free (smooth); no argument shows it
omarazer alert on "#ff0000"     # whole mouse one color until `omarazer alert off`; not saved to the profile
omarazer preset                 # print the input-remapper preset the buttons produce
omarazer                        # open the window
```

## Things to know

- A wireless mouse that has gone to sleep reports zeros. `status` says
  `"awake": false`; move the mouse, then retry.
- If OpenRazer can't start, `status` names the reason (`problem`, `detail`),
  usually the user not being in the `openrazer` group yet (log out and in).
- A spectrum or wave with custom colors is animated by `omarazer service`
  (on the session bus as `dev.omarazer.Lighting`), which also puts driver
  mode back after the mouse sleeps when `takeOverButtons` is on. OmaRazer
  starts and stops it by itself; don't start or kill it by hand.
- Hypershift (hold one button for a second set of actions) lives in each
  profile as `"hypershift": {"button": "BTN_SIDE", "buttons": {...}}` in
  config.json, next to `"buttons"`; `omarazer preset` shows the
  combinations it becomes.
- Left click is never remapped, so a preset can't lock the user out.
- The multi-function trigger, the DPI button and the scroll-mode button are
  handled inside the mouse until the profile has `"takeOverButtons": true`,
  which puts the mouse in driver mode. Then they're the inputs
  `MULTI_TRIGGER`, `DPI_BUTTON` and `SCROLL_MODE_BUTTON` in `"buttons"` and
  `"hypershift"`, and the mouse no longer does Sniper mode or DPI/scroll-mode
  switching itself.
- Edit button bindings, macros, per-LED colors and DPI values in the window
  (or in config.json, followed by `omarazer apply`).
