# Adding a device

Thank you for wanting to bring OmaRazer to your mouse! This guide explains
what OmaRazer needs to know about a mouse, where each piece lives in the code,
and how to send it in. You don't need to do everything at once: a pull request
that gets the USB ids and LED layout right is already a big help, and the
drawing can come later.

- [Before you start](#before-you-start)
- [Step 1: Probe your mouse](#step-1-probe-your-mouse)
- [Step 2: Find out what it sends](#step-2-find-out-what-it-sends)
- [Step 3: Map the LEDs](#step-3-map-the-leds)
- [Step 4: Teach OmaRazer the mouse](#step-4-teach-omarazer-the-mouse)
- [Step 5: Draw it](#step-5-draw-it)
- [Step 6: Write its hardware notes](#step-6-write-its-hardware-notes)
- [Step 7: Test and send the pull request](#step-7-test-and-send-the-pull-request)
- [Other brands](#other-brands)
- [Where we're heading](#where-were-heading)

## Before you start

- **Check OpenRazer supports your mouse.** OmaRazer controls Razer mice
  through [OpenRazer](https://openrazer.github.io/#devices). If your mouse
  isn't on its list, it needs OpenRazer support first: that's a contribution
  to OpenRazer, which we're happy to help with in an issue.
- **Open an issue** with the
  [device support template](https://github.com/Athesias/omarazer/issues/new?template=device-support.yml),
  even if you plan to do the work yourself. It lets others know someone's on
  it, and we can answer questions there.
- **Try it as it is.** OmaRazer falls back to any mouse OpenRazer reports, so
  DPI, polling and some lighting may already work. Note what does and
  doesn't.

## Step 1: Probe your mouse

```sh
tools/probe-device.sh > my-mouse.txt
```

It changes nothing on the mouse, and it masks serial numbers. It collects:

- the USB vendor and product ids (`1532:xxxx` for Razer);
- the input devices the mouse creates and the buttons each can send;
- everything OpenRazer offers for it: name, firmware, LED matrix size,
  maximum DPI, DPI stages, polling rate, device mode, and every D-Bus method
  (which tells us which effects, brightness controls and scroll features it
  has).

Attach `my-mouse.txt` to your issue.

Most Razer mice have **two or more product ids**: one over the cable, one for
the wireless dongle, sometimes more for special editions. Run the probe both
ways if your mouse has both.

## Step 2: Find out what it sends

For every button, we need to know what Linux receives. The easiest way:

1. Install OmaRazer and open **Buttons → Learn a button…**.
2. Press each button. A known button gets selected; an unknown one is added to
   the list with its Linux name.
3. Buttons where nothing happens are handled inside the mouse (DPI buttons,
   profile buttons, sniper triggers, scroll-mode toggles).

For those, try **driver mode** (a mode where the mouse sends those buttons to
Linux instead). Most recent Razer mice support it:

```sh
# Find your mouse's serial: omarazer status --json, or the probe output.
busctl --user call org.razer /org/razer/device/<serial> razer.device.misc setDeviceMode yy 3 0
# Press the buttons now, with evtest or Learn a button, then go back:
busctl --user call org.razer /org/razer/device/<serial> razer.device.misc setDeviceMode yy 0 0
```

`evtest` (from the `evtest` package) on the mouse's `input0` event device
shows every code. The OpenRazer driver turns the "report 4" codes into
`BTN_TASK` (sniper), `BTN_MOUSE + 8` / `+ 9` (DPI up / down), `+ 10`
(profile), `+ 11` (DPI cycle) and `+ 12` (scroll mode). Note which physical
button sends which.

Also check whether the mouse **leaves driver mode when it sleeps** (the
Basilisk V3 Pro 35K does). Set driver mode, leave the mouse alone until it
sleeps, wake it, and run `getDeviceMode` again.

## Step 3: Map the LEDs

The probe's `Matrix` line gives the LED matrix size, such as `1 13` (one row
of 13). We need to know which LED is where. With OmaRazer running on your
mouse:

1. **Lighting → Per-LED**, turn on **Identify LEDs on hover**.
2. Hover each LED in the list order (the drawing will be wrong for now; that's
   fine). Note which physical LED lights up for each index.

Or set them one at a time from the command line:

```sh
# Light only LED 3 (of 13) white: [row, first, last, r,g,b × 13]
python3 - <<'PY'
import subprocess
n, lit = 13, 3
rgb = []
for i in range(n): rgb += [255, 255, 255] if i == lit else [0, 0, 0]
args = ["busctl", "--user", "call", "org.razer", "/org/razer/device/SERIAL",
        "razer.device.lighting.chroma", "setKeyRow", "ay", str(3 + 3 * n), "0", "0", str(n - 1)] + [str(v) for v in rgb]
subprocess.run(args, check=True)
subprocess.run(["busctl", "--user", "call", "org.razer", "/org/razer/device/SERIAL",
                "razer.device.lighting.chroma", "setCustom"], check=True)
PY
```

Write down the order: which index is the logo, the wheel, and how the strip
runs.

## Step 4: Teach OmaRazer the mouse

Today, the device-specific knowledge is spread over a handful of places. This
list is the checklist for a new mouse:

| What | Where | Notes |
|---|---|---|
| USB product ids | `src/razerdevice.cpp` (`refresh`), `src/remapper.cpp` (`BasiliskProducts`), `src/inputlistener.cpp` | The mice OmaRazer prefers, finds input devices for, and listens to |
| Default input-remapper group name | `src/remapper.cpp` (`deviceKey`) | Used only when the devices can't be found |
| Logo and wheel LED indices | `src/backend.cpp` (`LogoLed`, `WheelLed`) | Zones and theme lighting use these |
| LED layout for animations | `src/cycle.cpp` (`frame`) | Wave treats LEDs 0–1 as the middle and 2+ as the strip |
| Theme LED colors | `src/theme.cpp` (`ledColors`) | Same assumption: 0 logo, 1 wheel, the rest the strip |
| Built-in per-LED presets | `src/store.cpp` (`builtinLightingPresets`) | Built for 13 LEDs; they're padded or cut to the real count |
| Button list | `src/backend.cpp` (`buttons()`, the `known` table) | Each button's id, label and where it sits |
| The mouse's own buttons in driver mode | `src/macros.cpp` (`input`, `onboardButtons`) | The codes the trigger, DPI and scroll-mode buttons send |
| The drawing | `src/qml/MouseView.qml` | See the next step |
| Page text | `src/qml/LightingPage.qml` ("13 LEDs: ..."), `src/qml/OverviewPage.qml` | Wording that mentions the Basilisk |

Everything else, such as profiles, macros, Hypershift, presets, the CLI and
the service, works for any mouse without changes.

**This is the part we most want to improve.** The goal is a single *device
description* per mouse (USB ids, LED layout, buttons, drawing) that the rest
of the app reads, so adding a mouse is adding one file. If you're the first
person adding a second mouse, it's a great moment to make that change, and
we'll gladly review it as part of your PR or a separate one. Talk it through
in your issue first so the design fits both mice.

## Step 5: Draw it

`src/qml/MouseView.qml` draws the mouse from the top, traced from a photo:

- The **silhouette, grips, palm and main buttons** are SVG paths
  (`PathSvg`) in the photo's coordinates (the Basilisk's are about 256 × 406).
- The **main buttons** use their path as a `containmentMask`, so clicks land
  exactly on them.
- **Side buttons and small buttons** are rounded rectangles with a
  `MouseArea` and a `buttonId`, so they can be clicked and highlighted.
- The **underglow** is a list of points (`underglow`) in LED order, with a
  radial glow at each. The wheel LED is drawn as the strips beside the wheel,
  and the logo as a ring on the palm.
- All colors come from `theme`: `view.shell`, `view.part`, `view.trim`,
  `view.outline`.

How to trace a new mouse:

1. Take a straight top-down photo (or use a product shot), and crop it to the
   mouse.
2. Open it in Inkscape (or any vector editor), set the canvas to the photo's
   size, and trace the outline, the grips, the main buttons and the palm as
   paths. Keep them simple: 10 to 30 points each is plenty.
3. Copy each path's `d` attribute into a `PathSvg { path: "..." }`.
4. Place the LEDs, side buttons and wheel by reading coordinates off the
   photo.

Check the result by rendering it next to the photo, and in both light and
dark Omarchy themes.

## Step 6: Write its hardware notes

Add `docs/hardware/<your-mouse>.md`, like
[the Basilisk's](hardware/basilisk-v3-pro-35k.md): USB ids, the LED map,
what each button sends (in normal and driver mode), whether driver mode
survives sleep, frame timing if you measured it, and anything surprising.
These notes are as valuable as the code: they're how the next person avoids
rediscovering it all.

Add your mouse to the **Supported devices** table in the README too.

## Step 7: Test and send the pull request

- `bin/build && bin/test` must pass. Add tests for anything you changed in
  logic (see `tests/omarazer_tests.cpp`).
- Install it (`bin/install`) and go through every page with your mouse:
  lighting effects and presets, Identify LEDs, DPI stages, polling, each
  button's remap, Hypershift, a macro, power and scroll settings, sleep and
  wake.
- Make sure the Basilisk V3 Pro 35K still works the same. If you don't have
  one, say so in the PR and we'll test it.
- Include screenshots of the drawing and the Lighting page with your mouse.
- Fill in the pull request template.

Then open the pull request. We'll review it, and probably ask a few
questions. Thank you!

## Other brands

OmaRazer is built on OpenRazer today, but most of it isn't Razer-specific.
The settings, profiles, undo, the interface, the lighting effects and
presets, the remaps, Hypershift and macros (via input-remapper, which works
with any mouse) would all carry over. What would need a new backend is
`RazerDevice`, the part that talks to the mouse:

| Brand | Likely backend |
|---|---|
| Logitech | [libratbag](https://github.com/libratbag/libratbag) (`ratbagd`, DPI and buttons), [OpenRGB](https://openrgb.org) (lighting) |
| SteelSeries | libratbag, OpenRGB, or [rivalcfg](https://github.com/flozz/rivalcfg) |
| Corsair, Glorious, Roccat, ... | libratbag and/or OpenRGB, depending on the model |

Remapping, Hypershift and macros would work on day one for any mouse
input-remapper sees, even before a backend exists for its lighting and DPI.

If you'd like to work on another brand, please **open an issue before
writing code**, so we can agree on the shape of a `Device` interface that
both backends implement. That's a design change, and getting it right once
will make every brand after it easy.

## Where we're heading

1. **Device descriptions**: one file per mouse instead of knowledge spread
   through the code (see [Step 4](#step-4-teach-omarazer-the-mouse)).
2. **A device backend interface**, with OpenRazer as the first
   implementation, so other backends can follow.
3. **More mice**, starting with the ones contributors own and test.

Every step of that is open for contributions. If you have a mouse that isn't
supported yet, you're exactly who we're looking for.
