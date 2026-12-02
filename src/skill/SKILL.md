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
omarazer lighting spectrum      # also: wave, accent (follows the Omarchy theme), off
omarazer preset                 # print the input-remapper preset the buttons produce
omarazer                        # open the window
```

## Things to know

- A wireless mouse that has gone to sleep reports zeros. `status` says
  `"awake": false`; move the mouse, then retry.
- If OpenRazer can't start, `status` names the reason (`problem`, `detail`),
  usually the user not being in the `openrazer` group yet (log out and in).
- Left click is never remapped, so a preset can't lock the user out.
- The sensitivity clutch, the DPI button and the scroll-mode button are
  handled inside the mouse and can't be remapped.
- Edit button bindings, macros, per-LED colors and DPI values in the window
  (or in config.json, followed by `omarazer apply`).
