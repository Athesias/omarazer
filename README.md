# OmaRazer

![OmaRazer's lighting page](docs/screenshot.png)

One window for everything a Razer Basilisk V3 Pro 35K can do on Linux, built
the way Omarchy's own apps are: Qt Quick, keyboard first, following the
Omarchy theme accent and window rounding live.

- **Lighting**: static color, the Omarchy theme accent (optionally kept in
  step after theme changes even while OmaRazer is closed), spectrum, wave,
  per-zone colors (wheel, logo, underglow), and per-LED colors for all 13
  LEDs. Brightness for the underglow, logo and wheel separately. Hover the
  drawing with "Identify LEDs" on to light that LED on the real mouse.
- **Performance**: up to five DPI stages from 100 to 35,000, with separate
  X and Y if you want them, and polling at 125, 500 or 1000 Hz. The stage
  the mouse's own DPI button picks shows up live.
- **Buttons**: give any button (right, wheel click, scroll up and down, wheel
  tilt, the two side buttons, and any other button you teach it with
  "Learn a button") a key, a shortcut, another mouse button, a macro, text to
  type, scrolling, or nothing at all. Left click always stays left click.
- **Macros**: record keys and clicks with their timing, or build them step by
  step (press, hold, release, wait, type, scroll), then play them once, a
  number of times, while held, or until pressed again.
- **Power & scroll**: sleep timer, low battery warning level, battery and
  charging status, tactile or free-spin wheel, smart reel, scroll
  acceleration.
- **Profiles**: named sets of all of the above (macros are shared), switched
  from the window, the sidebar, or a key binding (`omarazer profile Gaming`).
- Undo and redo for every change.

## How it works

OmaRazer doesn't talk to the hardware itself. Lighting, DPI, polling, power
and scroll go through the [OpenRazer](https://openrazer.github.io) daemon
over D-Bus. Button remaps and macros become an
[input-remapper](https://github.com/sezanzeb/input-remapper) preset named
`OmaRazer`, so they keep working with OmaRazer closed and come back at every
login. Settings live in `~/.config/omarazer/config.json`, and at login
`omarazer apply` puts the active profile back on the mouse (waiting for it to
wake if it's asleep).

The sensitivity clutch, the DPI button and the scroll-mode button work inside
the mouse and send nothing to Linux, so they keep their built-in jobs.

## Requirements

- `openrazer-daemon` and `openrazer-driver-dkms`, with your user in the
  `openrazer` group (`sudo gpasswd -a $USER openrazer`, then log out and in)
- `input-remapper` from the AUR, with `input-remapper.service` enabled, for
  buttons and macros

## Keyboard

| Key | Action |
| --- | --- |
| `1` – `7` | Go to a page |
| `Ctrl+Tab` / `Ctrl+Shift+Tab` | Next / previous page |
| `Space` / `Shift+Space` | Next / previous DPI stage |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / redo |
| `?` | Show the shortcuts |
| `Q` | Quit |

## Command line

```sh
omarazer status [--json]          # battery, DPI, polling, profile
omarazer apply [--wait SECONDS]   # apply the active profile
omarazer profile [NAME]           # list or switch profiles
omarazer dpi 1-5|next|prev        # switch DPI stage
omarazer lighting static "#44d17a" # or spectrum, wave, accent, off
omarazer preset                   # the input-remapper preset the buttons produce
omarazer skill install            # agent skill in ~/.claude/skills/omarazer
```

## Build

```sh
bin/build     # build/omarazer
bin/test      # the Qt Test suite, offscreen
bin/install   # makepkg -fsi: installs the binary, launcher entry, icon, and login restore
```

## License

MIT. The theme and translation code follow Omacut and Monologue by David
Heinemeier Hansson (MIT).
