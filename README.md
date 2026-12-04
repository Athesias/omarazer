# OmaRazer

**One window for everything your Razer mouse can do on Linux**: lighting,
DPI, polling, button remaps, macros, Hypershift and profiles. It's built the
way [Omarchy](https://omarchy.org)'s own apps are (Qt Quick, keyboard first)
and follows your Omarchy theme live.

![The Overview page](docs/screenshots/overview.png)

OmaRazer currently supports the **Razer Basilisk V3 Pro 35K**, the mouse it
was built with and tested on, and is meant to grow. **If you have another
Razer mouse (or, later, another brand), your pull request is very welcome.**
[Adding a device](docs/adding-a-device.md) walks through it step by step,
and `tools/probe-device.sh` collects everything we need to know about your
mouse in one go. See [Help support more mice](#help-support-more-mice).

> OmaRazer is an independent, community project. It isn't made, endorsed or
> supported by Razer Inc. "Razer", "Basilisk", "Hypershift" and "Synapse"
> are trademarks of Razer Inc., used here only to say what OmaRazer works
> with.

---

## Contents

- [Features](#features)
- [Screenshots](#screenshots)
- [Supported devices](#supported-devices)
- [Install](#install)
- [First steps](#first-steps)
- [How it works](#how-it-works)
- [Keyboard](#keyboard)
- [Command line](#command-line)
- [Documentation](#documentation)
- [Help support more mice](#help-support-more-mice)
- [Building and testing](#building-and-testing)
- [License](#license)

## Features

**Lighting**
- Static color, spectrum, wave, per-zone colors (scroll wheel, logo,
  underglow), per-LED colors for all 13 LEDs, or off.
- **Omarchy theme lighting**: the theme's accent on every LED, its palette
  around the underglow, or the gradient of its active window border, with
  "vivid" colors so soft themes don't wash out. It can keep following theme
  changes even while OmaRazer is closed.
- **Your own colors for spectrum and wave** (2 to 8 colors) at any speed, from
  one cycle a minute to two a second, animated by a small background service.
- **Presets** for every effect: save your own (shared by every profile), or
  start from the built-in ones (Rainbow, Sunset, Ocean, Fire, Aurora,
  Synthwave and more).
- Separate brightness for the underglow, the logo and the scroll wheel.
- "Identify LEDs on hover" lights the LED under your pointer on the real mouse.

**Performance**
- Up to five DPI stages from 100 to 35,000 DPI, with separate X and Y if you
  want them. The stage picked with the mouse's DPI button shows up live.
- Polling rate of 125, 500 or 1000 Hz.

**Buttons, Hypershift and macros**
- Give any button a key, a shortcut, another mouse button, a macro, text to
  type, scrolling, or nothing at all. Left click always stays a left click,
  so a remap can never lock you out.
- **Hypershift**, like Razer Synapse: hold one button and every other button
  switches to a second action. Left click and the wheel can have Hypershift
  actions too.
- **The mouse's own buttons**: the multi-function trigger, the DPI button
  and the scroll-mode button normally work inside the mouse. One switch
  hands them to Linux so you can remap them, use them as raw mouse buttons,
  or make the trigger your Hypershift button.
- **Learn a button**: press a button you don't see in the list and OmaRazer
  adds it.
- **Macros**: record keys and clicks with their timing, or build them step by
  step (press, hold, release, wait, type text, scroll). Play them once, a
  number of times, while held, or until pressed again.
- Remaps and macros run through input-remapper, so **they keep working with
  OmaRazer closed** and come back at every login.

**Everything else**
- Sleep timer, low battery warning, battery and charging status.
- Tactile or free-spin scroll wheel, smart reel, scroll acceleration.
- **Profiles**: named sets of all of the above, switched from the window,
  the sidebar, the command line, or a Hyprland key binding.
- Undo and redo for every change.
- Themed by your Omarchy theme live: background, text, accent, palette, light
  themes, and Hyprland's window rounding.
- **In the Omarchy bar**: the battery, a tactile/smooth scroll switch, and a
  mouse that turns red while a coding agent (Claude Code, Codex, anything in
  herdr) waits for you. See [the bar widget](omarchy-plugin/README.md).
- A command line for scripts and key bindings, and an agent skill so coding
  agents can change your mouse settings for you.

## Screenshots

| | |
|---|---|
| ![Lighting following the Omarchy theme](docs/screenshots/lighting-theme.png) | ![Per-LED colors with presets](docs/screenshots/lighting-per-led.png) |
| **Omarchy theme lighting**: the underglow takes the theme's window-border gradient. | **Per-LED colors** with built-in and saved presets. |
| ![A wave with your own colors](docs/screenshots/lighting-wave.png) | ![DPI stages and polling](docs/screenshots/performance.png) |
| **Wave with your own colors** and speed. | **DPI stages** and polling rate. |
| ![Button remapping](docs/screenshots/buttons.png) | ![Hypershift actions](docs/screenshots/buttons-hypershift.png) |
| **Button remaps**: shortcuts on the side buttons and wheel tilt. | **Hypershift**: hold the trigger and the wheel controls the volume. |
| ![Taking over the mouse's own buttons](docs/screenshots/buttons-onboard.png) | ![The macro editor](docs/screenshots/macros.png) |
| **The mouse's own buttons**, handed to Linux. | **Macros**, recorded or built step by step. |
| ![Power and scroll settings](docs/screenshots/power-scroll.png) | ![Profiles](docs/screenshots/profiles.png) |
| **Power & Scroll**, and details about the mouse. | **Profiles**, with a key binding for each. |

The screenshots follow whatever Omarchy theme is active; these use a dark
one. They were taken against a stand-in mouse, so the serial number is a
placeholder.

## Supported devices

| Mouse | USB ids | Status | Notes |
|---|---|---|---|
| Razer Basilisk V3 Pro 35K | `1532:00cc` (cable), `1532:00cd` (wireless dongle), `1532:00d6`, `1532:00d7` (Phantom Green Edition) | **Full support**, tested daily | [Hardware notes](docs/hardware/basilisk-v3-pro-35k.md) |
| Other mice that OpenRazer supports | | **Partial, untested** | OmaRazer falls back to any mouse the OpenRazer daemon reports. DPI, polling and the effects the mouse has should work; the drawing, the button list and the LED layout are the Basilisk's. |

**Want your mouse in this table?** See [Help support more mice](#help-support-more-mice).

## Install

OmaRazer is made for [Omarchy](https://omarchy.org) (Arch Linux with
Hyprland), and works on other Arch-based setups too.

### 1. Requirements

| Package | What it's for |
|---|---|
| `openrazer-daemon`, `openrazer-driver-dkms` | Talks to the mouse: lighting, DPI, polling, power, scroll |
| `input-remapper` (AUR) | Button remaps, Hypershift and macros |
| `qt6-base`, `qt6-declarative`, `qt6-wayland`, `qt6-svg` | The app itself |
| `base-devel` | Building the package |

```sh
sudo pacman -S --needed openrazer-daemon openrazer-driver-dkms qt6-base qt6-declarative qt6-wayland qt6-svg base-devel
yay -S input-remapper                # from the AUR, with any AUR helper
sudo gpasswd -a "$USER" openrazer  # then log out and back in
sudo systemctl enable --now input-remapper
systemctl --user enable --now openrazer-daemon
```

On Omarchy you can use `omarchy pkg add` and `omarchy pkg aur add` instead of
`pacman` and `yay`.

### 2. Build and install

```sh
git clone https://github.com/Athesias/omarazer.git
cd omarazer
bin/install
```

`bin/install` builds OmaRazer and installs it as an Arch package (it asks for
your password). That gives you:

- `omarazer` in `/usr/bin`, and **OmaRazer** in the app launcher
- a login entry that runs `omarazer apply --wait 900`, which puts your active
  profile back on the mouse at every login (waiting up to 15 minutes for it to
  wake)

Remove it again with `sudo pacman -R omarazer`. Your settings in
`~/.config/omarazer/` stay.

### 3. The bar widget (optional)

```sh
omarchy-plugin/install
```

Puts the mouse's battery in the Omarchy bar, with a panel for the scroll
wheel and agent alerts, and hooks Claude Code, Codex and Antigravity up to
it. [The bar widget](omarchy-plugin/README.md) explains what it changes.

## First steps

1. Open **OmaRazer** from the launcher (or run `omarazer`).
2. **Overview** shows the battery, DPI, polling and lighting at a glance. If
   something's wrong, such as the daemon not running or your user not yet in
   the `openrazer` group, a banner at the top says what and how to fix it.
3. **Lighting**: pick an effect. **Omarchy theme** is a good start: the mouse
   takes its colors from your theme and changes with it.
4. **Performance**: set the DPI stages you like. The DPI button on the mouse
   cycles through them.
5. **Buttons**: click a button on the drawing or in the list and give it an
   action. Changes apply straight away.
6. **Profiles**: save a second profile (say "Gaming") and switch between them
   from the sidebar.

The [user guide](docs/user-guide.md) goes through every page in detail.

## How it works

```
             ┌──────────────── OmaRazer (window or CLI) ────────────────┐
             │                                                         │
   lighting, DPI, polling,          button remaps, Hypershift,     custom spectrum/wave,
   power, scroll, driver mode       macros                         driver mode after sleep
             │                         │                                │
             ▼                         ▼                                ▼
   OpenRazer daemon (D-Bus)    input-remapper preset          omarazer service
             │                 "OmaRazer" (runs as root)      (background, D-Bus)
             ▼                         │                                │
   openrazer kernel driver ◄───────────┴── events from the mouse        │
             │                                                          │
             └──────────────────────► the mouse ◄───────────────────────┘
```

- OmaRazer never talks to the hardware itself. Lighting, DPI, polling, power
  and scroll go through the [OpenRazer](https://openrazer.github.io) daemon
  over D-Bus.
- Button remaps, Hypershift and macros become an
  [input-remapper](https://github.com/sezanzeb/input-remapper) preset named
  `OmaRazer`, which input-remapper loads at every login. That's why they work
  with OmaRazer closed.
- The mouse's own spectrum and wave only play a fixed rainbow at a fixed
  speed. A spectrum or wave with your colors is played by `omarazer service`,
  a small background process that sends the mouse about 20 frames a second
  (fewer when nothing changes), waits while the mouse sleeps, and exits when
  it's no longer needed.
- Settings live in `~/.config/omarazer/config.json`.

[Architecture](docs/architecture.md) explains each part and how they fit
together.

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
omarazer status [--json]           # battery, DPI, polling, profile
omarazer apply [--wait SECONDS]    # apply the active profile
omarazer profile [NAME]            # list or switch profiles
omarazer dpi 1-5|next|prev         # switch DPI stage
omarazer lighting static "#44d17a" # or spectrum, wave, off
omarazer lighting theme palette    # follow the Omarchy theme: accent, palette or gradient
omarazer lighting wave "#ff3fb4,#8a3ffc,#00e5ff" 3  # your colors, 3 s a cycle
omarazer lighting spectrum rainbow # back to the mouse's own rainbow
omarazer lighting preset [NAME]    # list lighting presets, or apply one
omarazer scroll [tactile|free|toggle]  # the scroll wheel mode
omarazer alert on [COLOR] | off    # the whole mouse one color, for a while
omarazer preset                    # the input-remapper preset the buttons produce
omarazer skill install             # agent skill in ~/.claude/skills/omarazer
```

For example, to switch profiles with a key in Omarchy, add this to
`~/.config/hypr/bindings.lua`:

```lua
o.bind("SUPER + ALT + G", "Gaming profile", "omarazer profile Gaming")
```

The [command line reference](docs/cli.md) has every command, option and
output.

## Documentation

| Guide | What's in it |
|---|---|
| [User guide](docs/user-guide.md) | Every page of the window, in detail |
| [Lighting](docs/lighting.md) | Effects, Omarchy theme lighting, custom cycles, presets, the LED layout |
| [Buttons, Hypershift and macros](docs/buttons.md) | Remaps, Hypershift, the mouse's own buttons, raw mouse buttons, global shortcuts on Wayland (Discord), games |
| [Command line](docs/cli.md) | Every command and option |
| [The bar widget](omarchy-plugin/README.md) | Battery, scroll mode and agent alerts in the Omarchy bar |
| [Configuration](docs/configuration.md) | The `config.json` format, field by field |
| [Architecture](docs/architecture.md) | How OmaRazer is put together, for contributors |
| [Troubleshooting](docs/troubleshooting.md) | When something doesn't work |
| [Adding a device](docs/adding-a-device.md) | Supporting a new mouse, step by step |
| [Basilisk V3 Pro 35K hardware notes](docs/hardware/basilisk-v3-pro-35k.md) | What we learned about this mouse |
| [Contributing](CONTRIBUTING.md) | Building, testing, and sending a pull request |

## Help support more mice

OmaRazer started with one mouse, but nearly everything in it (the lighting
engine, profiles, remaps, Hypershift, macros, the CLI) works with any mouse
once OmaRazer knows its shape. What a new mouse needs is mostly *knowledge*:
its USB ids, where its LEDs are, what its buttons send, and a drawing of it.
**You don't have to be a C++ or QML expert to help.**

Ways to help, from least to most effort:

1. **Run the probe and open an issue.** Run `tools/probe-device.sh > my-mouse.txt`
   and attach the file to a
   [device support request](https://github.com/Athesias/omarazer/issues/new?template=device-support.yml).
   That alone tells us most of what we need.
2. **Test.** If your mouse is already partly working, tell us what does and
   doesn't.
3. **Send a pull request.** [Adding a device](docs/adding-a-device.md)
   explains each step: the USB ids, the LED layout, the button list, the
   drawing, and the hardware notes.

**Other brands** (Logitech, SteelSeries, Corsair, Glorious, Pulsar and more)
are on the roadmap. OmaRazer's lighting, remapping and profile parts don't
depend on Razer at all. Only the part that talks to the mouse
(`RazerDevice`, over OpenRazer) does, and that's where a second backend
would plug in: [libratbag](https://github.com/libratbag/libratbag),
[OpenRGB](https://openrgb.org) or a vendor's own protocol. If you'd like to
help with that, open an issue to talk it through first. Early input shapes
the design.

## Building and testing

```sh
bin/build     # build/omarazer
bin/test      # the Qt Test suite, offscreen
bin/install   # build and install the Arch package
node omarchy-plugin/tests/model.test.js   # the bar widget's logic
```

See [CONTRIBUTING.md](CONTRIBUTING.md) for the development workflow, code
style and pull request checklist.

## License

MIT, see [LICENSE](LICENSE). The theme and translation code follow Omacut and
Monologue by David Heinemeier Hansson (MIT).
