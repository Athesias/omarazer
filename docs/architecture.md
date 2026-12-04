# Architecture

This is a map of OmaRazer for contributors: what each part does, how a change
travels from the window to the mouse, and where to look when you want to
change something.

- [The big picture](#the-big-picture)
- [Source layout](#source-layout)
- [How a change reaches the mouse](#how-a-change-reaches-the-mouse)
- [The device layer](#the-device-layer)
- [Buttons: the input-remapper preset](#buttons-the-input-remapper-preset)
- [The background service](#the-background-service)
- [Sleep and wake](#sleep-and-wake)
- [Theming](#theming)
- [Tests](#tests)
- [Design rules](#design-rules)

## The big picture

OmaRazer is one C++ binary with a Qt Quick (QML) interface, built with
`qmake6`. That binary is four programs in one:

| Run as | It is |
|---|---|
| `omarazer` | The window |
| `omarazer status`, `apply`, `dpi`, ... | The command line: does one thing and exits |
| `omarazer service` | The background service: custom lighting animations, and keeping driver mode on |
| `omarazer apply --wait 900` | The login entry, which waits for the mouse and applies the profile |

It never talks to hardware directly. It relies on two system services:

- **OpenRazer** (`openrazer-daemon` and its kernel driver) for everything the
  mouse does itself: lighting, DPI, polling, power, scroll and device mode.
  OmaRazer calls it over the session D-Bus.
- **input-remapper** for everything to do with button presses: remaps,
  Hypershift and macros. OmaRazer writes it a preset and asks its system
  service to load it.

## Source layout

| File | Responsibility |
|---|---|
| `src/main.cpp` | Entry point: the CLI if there's a command, otherwise the window |
| `src/cli.cpp` | Every `omarazer <command>` |
| `src/backend.{h,cpp}` | The heart of the app: the settings document, profiles, undo and redo, and applying settings to the mouse and input-remapper. Exposed to QML as `backend`. |
| `src/store.{h,cpp}` | Loading, saving and *normalizing* settings: defaults, validation, migrations, built-in lighting presets |
| `src/razerdevice.{h,cpp}` | The device layer: every OpenRazer D-Bus call, sleep detection, live values (battery, DPI) |
| `src/remapper.{h,cpp}` | Writing the input-remapper preset and autoload entry, and driving `input-remapper-control` |
| `src/macros.{h,cpp}` | Turning bindings, macros and Hypershift into input-remapper mappings and macro scripts |
| `src/keycodes.{h,cpp}`, `keycodes_table.cpp` | Linux key names and codes, and readable labels |
| `src/inputlistener.{h,cpp}` | "Learn a button": reads the mouse's raw input events |
| `src/cycle.{h,cpp}` | The math for custom spectrum and wave frames |
| `src/lightingservice.{h,cpp}` | `omarazer service`: the animator, driver-mode keeping, and its D-Bus interface |
| `src/alert.{h,cpp}` | `omarazer alert`: a temporary color, kept in `$XDG_RUNTIME_DIR`, that every lighting path shows instead of the profile's |
| `src/theme.{h,cpp}` | Reading the Omarchy theme, the palette the UI uses, and theme LED colors |
| `src/translator.{h,cpp}`, `src/i18n/` | Translations |
| `src/qml/` | The interface: `Main.qml` and one file per page, plus shared components (`Card`, `MouseView`, `ColorPicker`, ...) |
| `src/qml/MouseView.qml` | The mouse drawing, traced from a photo: shapes, LED positions, clickable buttons |
| `src/skill/SKILL.md` | The agent skill installed by `omarazer skill install` |
| `omarchy-plugin/` | The Omarchy bar widget (QML, run by the Omarchy shell): it only calls the `omarazer` command line |
| `tests/omarazer_tests.cpp` | The Qt Test suite |
| `pkgbuild/` | The Arch package: PKGBUILD, desktop entries, icon |
| `tools/probe-device.sh` | Collects what's needed to support a new mouse |

## How a change reaches the mouse

Say you drag the logo brightness slider:

1. **QML** calls `backend.set("lighting.logoBrightness", 60)`.
2. **`Backend::set`** builds the new profile with `Store::set`, runs it through
   `Store::normalized` (which clamps and fills in defaults), and calls
   `commit`.
3. **`commit`** pushes the old document onto the undo stack, saves
   `config.json` (debounced, written atomically), emits `profileChanged` so
   every page redraws, and calls **`applyDifferences`**.
4. **`applyDifferences`** compares the old and new profile section by section
   (`dpi`, `pollRate`, `lighting`, `scroll`, `power`, `takeOverButtons`,
   `buttons` and `hypershift`) and applies only those that changed.
5. **`applySection("lighting")`** calls `applyLighting`, which calls
   `RazerDevice::setBrightness("logo", 60)`.
6. **`RazerDevice`** makes the D-Bus call
   `razer.device.lighting.logo.setLogoBrightness(60.0)` to OpenRazer.

Undo and redo swap whole documents and go through the same
`applyDifferences`, so they always leave the mouse matching the screen.

The command line uses the same `Backend`, so `omarazer lighting off` takes
exactly this path. The window watches `config.json` and reloads it when
something else (the CLI, a hook, a text editor) changes it.

## The device layer

`RazerDevice` is the only place that knows about OpenRazer:

- `refresh()` asks the daemon for its devices and picks the mouse: a known
  Basilisk V3 Pro 35K if there is one, otherwise the first mouse. It reads
  the name, firmware, driver version, maximum DPI, polling rate and LED
  matrix size.
- `refreshLive()` reads the live values (DPI stages, battery, charging, DPI).
  A sleeping wireless mouse reports no DPI stages, which is how OmaRazer
  tells sleep apart from a real answer. When the mouse wakes, it emits
  `woke()`.
- Setters (`setDpiStages`, `setEffect`, `setMatrix`, `setFrame`,
  `setDriverMode`, ...) each map to one or two D-Bus calls.
- `snapshot()` reads the mouse's current settings, used for the very first
  profile.
- When something goes wrong, `problem()` and `problemDetail()` explain it in
  plain words, such as the daemon not running or the user not in the
  `openrazer` group yet.

A device service name can be passed in, which the tests use to point it at a
service nobody owns. The screenshots in these docs are made the same way,
against a stand-in daemon on a private bus.

## Buttons: the input-remapper preset

`Backend::applyButtons` calls `Macros::preset(buttons, macros, hypershift)`,
which returns input-remapper 2 mappings, and `Remapper::apply` writes them:

- **One mapping per bound input.** `input_combination` holds the input's
  event type and code (`EV_KEY` for buttons, `EV_REL` past a threshold for
  wheel and tilt directions). `output_symbol` is a key combination
  (`KEY_LEFTCTRL + KEY_C`), `disable`, or a macro script
  (`key_down(KEY_LEFTCTRL).key(KEY_A).key_up(KEY_LEFTCTRL)`).
- **Wheel directions** also get a mapping that disables their
  high-resolution twin (`REL_WHEEL_HI_RES`), or apps would still scroll.
- **Hypershift**: the Hypershift button maps to `disable`, and each
  Hypershift binding becomes the combination `[Hypershift button, input]` with
  `release_combination_keys: false`. input-remapper ranks longer combinations
  first, so the combination wins while the button is held.
- **Left click** is never remapped on its own.

`Remapper` finds the mouse's input-remapper *group* name (the shortest name
among its event devices in `/sys/class/input`), writes
`~/.config/input-remapper-2/presets/<group>/OmaRazer.json`, turns on autoload
for it in input-remapper's `config.json`, and runs `input-remapper-control`
to start (or, with no mappings, stop) injection. For "Learn a button" it
pauses injection so the raw events are readable, then resumes.

## The background service

`omarazer service` (`src/lightingservice.cpp`) is a small, separate process
with two jobs:

- **Custom spectrum and wave.** The mouse can't store an animation, so the
  `Animator` computes a frame with `Cycle::frame` every 50 ms, skips it if
  it's identical to the last one, and sends it with `setKeyRow` (and
  `setCustom` once, then every few seconds in case something switched the
  effect). A frame takes about 40 ms to reach a wireless mouse.
- **Keeping driver mode.** The mouse leaves driver mode whenever it sleeps,
  so on every `woke()` the service sets it again.

It registers `dev.omarazer.Lighting` on the session bus. The window and CLI
start it with `QProcess::startDetached` when it's needed (only when the
binary is the installed `omarazer`, never from tests), control it with
`Play`, `Stop`, `Hold` and `KeepDriverMode`, and it exits by itself when it
has nothing left to do. While the window identifies an LED, `Hold(true)`
pauses the animation so the two don't fight.

## Sleep and wake

Wireless mice sleep, and a sleeping mouse doesn't answer. The rules:

- Changes made while the mouse sleeps are saved, and `Backend::deviceWoke`
  applies the whole profile when it wakes.
- `RazerDevice::refreshLive` runs on a timer in the window and in the service,
  and that's what notices a wake.
- At login, `omarazer apply --wait 900` checks every two seconds until the
  mouse answers.
- A profile created while the mouse slept gets the mouse's real settings
  (`snapshot`) the first time it's awake (`pendingSnapshot`).

## Theming

`Theme` reads `~/.local/state/omarchy/current/theme/colors.toml` (and older
themes' `color0`–`color15`) and Hyprland's rounding, and watches them for
changes. It gives QML every color the interface uses (`theme.background`,
`theme.surface`, `theme.accent`, `theme.text`, ...), plus helpers such as
`theme.mix(a, b, t)` and `theme.onColor(color)`. No QML file hard-codes a
color.

The same class works out the LED colors for the Omarchy theme effect
(`Theme::ledColors`), including the "vivid" adjustment.

## Tests

`bin/test` builds and runs `tests/omarazer_tests.cpp` with Qt Test,
offscreen. The tests never touch a real mouse or your settings: each uses a
temporary config, a `RazerDevice` pointed at a D-Bus name nobody owns, and a
`Remapper` with a fake control command. They cover:

- settings normalization and migrations;
- profiles, undo and redo;
- lighting presets;
- custom cycle frames;
- theme parsing and LED colors;
- the input-remapper preset: keys, macros, wheel directions, Hypershift and
  the mouse's own buttons;
- learned buttons.

A pull request should keep `bin/test` passing and add tests for new
behavior.

## Design rules

- **The mouse always matches the screen.** Every change goes through
  `commit` and `applyDifferences`, including undo, the CLI and file reloads.
- **Settings are always valid.** Anything read from disk goes through
  `Store::normalized` first.
- **Remaps outlive the window.** Anything to do with buttons goes through
  input-remapper; anything that has to keep running goes in the service.
- **Never leave the user without a click.** Left click can't be remapped
  outside Hypershift.
- **Plain words.** Messages say what happened and what to do, without
  jargon.
- **Follow the theme.** Colors come from `theme`, never hard-coded.
