# Configuration

All settings live in one file, `~/.config/omarazer/config.json` (or
`$XDG_CONFIG_HOME/omarazer/config.json`). OmaRazer writes it whenever you
change something, atomically, so a crash never leaves half a file.

You can edit it by hand or with a script. An open OmaRazer window notices the
change and reloads it. To put the change on the mouse, run `omarazer apply`.
OmaRazer checks every value as it loads: anything missing gets its default,
and anything out of range is clamped or replaced, so a typo can't break the
app.

- [The whole file](#the-whole-file)
- [Profiles](#profiles)
  - [dpi](#dpi) · [pollRate](#pollrate) · [lighting](#lighting) · [buttons](#buttons) · [hypershift](#hypershift) · [takeOverButtons](#takeoverbuttons) · [extraButtons](#extrabuttons) · [scroll](#scroll) · [power](#power)
- [Macros](#macros)
- [Lighting presets](#lighting-presets)
- [Other files](#other-files)

## The whole file

```json
{
  "version": 1,
  "activeProfile": "Default",
  "profileOrder": ["Default", "Gaming"],
  "profiles": {
    "Default": { ... },
    "Gaming": { ... }
  },
  "macros": [ ... ],
  "lightingPresets": [ ... ]
}
```

| Field | |
|---|---|
| `version` | The file format, currently `1` |
| `activeProfile` | The name of the profile in use |
| `profileOrder` | The order profiles appear in |
| `profiles` | Every profile, by name |
| `macros` | Macros, shared by every profile |
| `lightingPresets` | Your saved lighting presets (the built-in ones aren't stored) |

## Profiles

A profile with every field at its default:

```json
{
  "dpi": {
    "stages": [{"x": 400, "y": 400}, {"x": 800, "y": 800}, {"x": 1600, "y": 1600},
               {"x": 3200, "y": 3200}, {"x": 6400, "y": 6400}],
    "active": 2,
    "linked": true
  },
  "pollRate": 1000,
  "lighting": {
    "mode": "spectrum",
    "color": "#44d17a",
    "zones": {"wheel": "#44d17a", "logo": "#44d17a", "underglow": "#44d17a"},
    "leds": ["#44d17a", "... 13 in all"],
    "waveDirection": 1,
    "spectrum": {"source": "mouse", "colors": ["#ff0000", "#ffff00", "#00ff00", "#00ffff", "#0000ff", "#ff00ff"], "seconds": 8},
    "wave": {"source": "mouse", "colors": ["... the same rainbow"], "seconds": 4},
    "themeStyle": "accent",
    "vivid": true,
    "brightness": 75,
    "logoBrightness": 75,
    "wheelBrightness": 75
  },
  "scroll": {"mode": 0, "acceleration": false, "smartReel": false},
  "power": {"idle": 300, "lowBattery": 10},
  "buttons": {},
  "hypershift": {"button": "", "buttons": {}},
  "takeOverButtons": false,
  "extraButtons": []
}
```

The first time OmaRazer runs, it reads DPI, lighting, scroll and power
settings from the mouse, so your first profile starts from what the mouse
already does rather than these defaults.

### dpi

| Field | Values |
|---|---|
| `stages` | 1 to 5 stages, each `{"x": DPI, "y": DPI}`. 100 to the mouse's maximum (35,000), rounded down to a multiple of 50. |
| `active` | The stage in use, counting from 1 |
| `linked` | `true` keeps X and Y the same in the window; `false` shows them separately |

### pollRate

`125`, `500` or `1000` (Hz). Anything else becomes `1000`.

### lighting

| Field | Values |
|---|---|
| `mode` | `static`, `theme`, `spectrum`, `wave`, `zones`, `custom` (per-LED) or `off` |
| `color` | `static`: the color, `#rrggbb` |
| `themeStyle` | `theme`: `accent`, `palette` or `gradient` |
| `vivid` | `theme`: brighten and saturate theme colors (`true` / `false`) |
| `spectrum`, `wave` | `{"source": "mouse" or "custom", "colors": [2 to 8 "#rrggbb"], "seconds": 0.5 to 60}`. `source: "mouse"` is the mouse's own rainbow; `custom` plays `colors`, with `seconds` for one full cycle. |
| `waveDirection` | `wave`: `1` (left to right) or `2` (right to left) |
| `zones` | `zones`: `{"wheel", "logo", "underglow"}` colors |
| `leds` | `custom`: one color per LED, in [LED order](lighting.md#the-leds): logo, wheel, then the 11 underglow LEDs |
| `brightness`, `logoBrightness`, `wheelBrightness` | 0 to 100: underglow, logo and scroll wheel |

The older mode `accent` is read as `theme` with `themeStyle: "accent"`.

### buttons

An object from input to binding:

```json
"buttons": {
  "BTN_EXTRA": {"action": "keys", "keys": ["KEY_LEFTCTRL", "KEY_C"]},
  "BTN_SIDE":  {"action": "mouse", "keys": ["BTN_MIDDLE"]},
  "TILT_LEFT": {"action": "macro", "macro": "a1b2c3d4"},
  "TILT_RIGHT": {"action": "text", "text": "Thanks!"},
  "BTN_RIGHT": {"action": "scroll", "direction": "down"},
  "DPI_BUTTON": {"action": "disabled"}
}
```

**Inputs**: `BTN_LEFT` (Hypershift only), `BTN_RIGHT`, `BTN_MIDDLE`,
`WHEEL_UP`, `WHEEL_DOWN`, `TILT_LEFT`, `TILT_RIGHT`, `BTN_SIDE` (back),
`BTN_EXTRA` (forward), `MULTI_TRIGGER`, `DPI_BUTTON`, `SCROLL_MODE_BUTTON`
(these three need [`takeOverButtons`](#takeoverbuttons)), and the Linux name
of any learned button.

**Bindings**:

| `action` | Other fields |
|---|---|
| `default` | None. Same as leaving the button out. |
| `keys` | `keys`: Linux key names held together, such as `["KEY_LEFTMETA", "KEY_D"]` |
| `mouse` | `keys`: one mouse button, `BTN_LEFT`, `BTN_RIGHT`, `BTN_MIDDLE`, `BTN_SIDE` or `BTN_EXTRA` |
| `macro` | `macro`: a macro's `id` |
| `text` | `text`: what to type |
| `scroll` | `direction`: `up`, `down`, `left` or `right`; optional `amount` (default 1) |
| `disabled` | None |

Key names are Linux's own (`KEY_A`, `KEY_F13`, `KEY_VOLUMEUP`, ...), as in
`/usr/include/linux/input-event-codes.h`.

### hypershift

```json
"hypershift": {
  "button": "MULTI_TRIGGER",
  "buttons": {
    "WHEEL_UP": {"action": "keys", "keys": ["KEY_VOLUMEUP"]},
    "BTN_LEFT": {"action": "keys", "keys": ["KEY_ENTER"]}
  }
}
```

`button` is the Hypershift button (`""` for none). It has to be a button that
can be held: not `BTN_LEFT`, not a wheel or tilt direction, and one of the
mouse's own buttons only with `takeOverButtons`. Anything else is reset to
`""`. `buttons` holds each button's Hypershift binding, in the same format as
[`buttons`](#buttons). A button that isn't listed keeps its normal binding
while Hypershift is held.

### takeOverButtons

`true` puts the mouse in driver mode, so the multi-function trigger, the DPI
button and the scroll-mode button reach Linux and can be remapped. See
[The mouse's own buttons](buttons.md#the-mouses-own-buttons).

### extraButtons

Buttons added with **Learn a button**, by Linux name, so they show in the
list. Binding a button that OmaRazer doesn't know adds it here automatically.

### scroll

| Field | Values |
|---|---|
| `mode` | `0` tactile, `1` free spin |
| `acceleration` | `true` / `false` |
| `smartReel` | `true` / `false` |

### power

| Field | Values |
|---|---|
| `idle` | Seconds without use before the mouse sleeps, 60 to 900 |
| `lowBattery` | Battery percentage for the low battery warning, 5 to 25 |

## Macros

```json
"macros": [
  {
    "id": "a1b2c3d4",
    "name": "Clear the field",
    "mode": "once",
    "repeat": 2,
    "steps": [
      {"type": "down", "key": "KEY_LEFTCTRL"},
      {"type": "tap", "key": "KEY_A"},
      {"type": "up", "key": "KEY_LEFTCTRL"},
      {"type": "wait", "ms": 80},
      {"type": "tap", "key": "KEY_DELETE"},
      {"type": "text", "text": "hello"},
      {"type": "wheel", "direction": "down", "amount": 3}
    ]
  }
]
```

| Field | Values |
|---|---|
| `id` | Any unique string; bindings refer to it |
| `name` | Shown in the window |
| `mode` | `once`, `repeat` (`repeat` times), `hold` (repeats while held), `toggle` (repeats until pressed again) |
| `steps` | `tap`, `down` and `up` take a `key` (a key or a `BTN_` mouse button); `wait` takes `ms`; `text` takes `text`; `wheel` takes `direction` and `amount` |

## Lighting presets

```json
"lightingPresets": [
  {
    "id": "5f3a9c1e",
    "name": "Desk glow",
    "mode": "custom",
    "values": {"leds": ["#00ff9c", "#8a3ffc", "..."]}
  }
]
```

`mode` is the effect the preset is for, and `values` holds only the fields
that effect uses: `color` for `static`; `themeStyle` and `vivid` for `theme`;
`spectrum` for `spectrum`; `wave` and `waveDirection` for `wave`; `zones` for
`zones`; `leds` for `custom`.

## Other files

| File | What it is |
|---|---|
| `~/.config/input-remapper-2/presets/<mouse>/OmaRazer.json` | The input-remapper preset OmaRazer generates from `buttons`, `hypershift` and `macros`. Rewritten on every change, so don't edit it. |
| `~/.config/input-remapper-2/config.json` | input-remapper's autoload list, where OmaRazer turns on autoload for its preset |
| `~/.config/omarchy/hooks/theme-set.d/omarazer` | The optional theme hook ("Keep following the theme while OmaRazer is closed") |
| `/etc/xdg/autostart/omarazer-restore.desktop` | Runs `omarazer apply --wait 900` at login (installed with the package) |
| `~/.claude/skills/omarazer/SKILL.md` | The agent skill, if you ran `omarazer skill install` |
