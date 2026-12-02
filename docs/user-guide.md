# User guide

This guide goes through OmaRazer's window page by page. Every change you make
is applied to the mouse straight away and saved; there's no Save button for
settings (the button and macro editors have one, because those are drafts
until you're done). `Ctrl+Z` undoes any change and `Ctrl+Shift+Z` redoes it.

- [The window](#the-window)
- [Overview](#overview)
- [Performance](#performance)
- [Lighting](#lighting)
- [Buttons](#buttons)
- [Macros](#macros)
- [Power & Scroll](#power--scroll)
- [Profiles](#profiles)
- [When the mouse is asleep](#when-the-mouse-is-asleep)

## The window

The sidebar lists the seven pages; `1` to `7` jump to them, and
`Ctrl+Tab` / `Ctrl+Shift+Tab` step through them. Below the pages:

- **Profile** switches the active profile.
- The battery and the current DPI.
- **Press ? for shortcuts** shows every keyboard shortcut.

If something keeps OmaRazer from reaching the mouse, a banner across the top
says what and how to fix it: the OpenRazer daemon isn't running, your user
isn't in the `openrazer` group yet (log out and back in after adding it), or no
Razer mouse is connected. If input-remapper is missing, the Buttons page
says so. See [Troubleshooting](troubleshooting.md).

OmaRazer follows your Omarchy theme live, light themes included: switch
themes and the window recolors itself.

## Overview

![Overview](screenshots/overview.png)

The mouse at a glance:

- **The drawing** shows the mouse with its LEDs in their current colors,
  animated when a spectrum or wave is playing.
- **Battery**: charge level, and whether it's charging (the mouse charges over
  its cable or a Razer charging dock).
- **Sensitivity**: the current DPI and the stages. Click a stage to switch to
  it, or press `Space` / `Shift+Space` anywhere in the window.
- **Polling rate** and **Lighting**, each with a **Change** button that takes
  you to the page where it's set.
- **Buttons & macros**: a summary of what you've remapped.

## Performance

![Performance](screenshots/performance.png)

### DPI stages

The mouse has up to five DPI stages, and its DPI button (behind the scroll
wheel) cycles through them.

- Pick the stage in use with the round button on the left.
- Drag a slider, type a value, or use **−** / **+** to set a stage's DPI. Values
  run from 100 to 35,000 and snap to steps of 50.
- **Add stage** adds one (up to five); **×** removes one.
- **Separate X and Y** gives each stage its own horizontal and vertical
  sensitivity, for players who like a different feel on each axis.

When you change the stage with the mouse's own DPI button, OmaRazer sees it
and shows it within a few seconds.

### Polling rate

How often the mouse reports its position: **125**, **500** or **1000 Hz**.
Higher is smoother and uses more battery. 1000 Hz is the most this mouse
does on its own dongle.

## Lighting

The Lighting page has a lot to it, so it has its own guide:
[Lighting](lighting.md). In short:

| Effect | What it does |
|---|---|
| **Static** | One color everywhere |
| **Omarchy theme** | Colors from your Omarchy theme: its accent, its palette, or its window-border gradient |
| **Spectrum** | All LEDs fade through colors together |
| **Wave** | Colors travel along the underglow |
| **Zones** | One color each for the scroll wheel, the logo and the underglow |
| **Per-LED** | Any color on each of the 13 LEDs |
| **Off** | All lights off |

Every effect (except Off) has **presets**, and there are separate
**brightness** sliders for the underglow, the logo and the scroll wheel.

![Per-LED colors](screenshots/lighting-per-led.png)

## Buttons

![Buttons](screenshots/buttons.png)

Buttons also has its own guide, [Buttons, Hypershift and macros](buttons.md),
including how to use mouse buttons as global shortcuts in apps like Discord.
In short:

1. **Pick a button** by clicking it on the drawing or in the list. The list
   shows what each button does now.
2. **Choose what it should do**:

   | Action | What it does |
   |---|---|
   | Default | What the button does out of the box |
   | Key or shortcut | One key or a combination, like `Ctrl + C` or `Super + D` |
   | Mouse button | Another mouse button, like a side button doing a middle click |
   | Macro | Plays one of your macros |
   | Type text | Types text, as a US keyboard would |
   | Scroll | Scrolls up, down, left or right |
   | Disabled | Does nothing |

3. **Save**. **Reset to default** gives the button its original job back.

**Left click** always stays a left click, so a remap can never leave you
without a way to click. It can still have a Hypershift action.

**Learn a button…** listens for the next button you press. Use it to find a
button that isn't in the list, or to check what a button sends.

### Hypershift

![Hypershift](screenshots/buttons-hypershift.png)

Pick a **Hypershift button** (a side button, the wheel click, or the
multi-function trigger) and switch **Editing** to **Hypershift actions**.
Now give buttons their second action: what they do *while the Hypershift
button is held*. A button without a Hypershift action keeps its usual one.

### The mouse's own buttons

![The mouse's own buttons](screenshots/buttons-onboard.png)

The multi-function trigger, the DPI button and the scroll-mode button work
inside the mouse and send nothing to Linux. Turn on **Let OmaRazer handle
them** (at the bottom of the page) and they become ordinary buttons you can
remap. While it's on, the trigger no longer drops to Sniper DPI, the DPI
button no longer switches stages, and the scroll-mode button no longer
switches the wheel. Details in [Buttons](buttons.md#the-mouses-own-buttons).

## Macros

![Macros](screenshots/macros.png)

A macro is a list of steps the mouse plays back when you press the button
it's on. Macros are shared by every profile.

1. **New macro**, and give it a name.
2. Add steps, either:
   - **Record**: press keys and click; OmaRazer adds each one as a step.
     **Record delays** keeps the time between them as waits.
   - or build it by hand with **Add**: a key press (tap, hold down or
     release), a **Wait** in milliseconds, **Text** to type, or a scroll.
3. Reorder steps with the arrows, change a wait with **−** / **+**, and
   remove steps with **×**.
4. Choose **When pressed**:

   | Mode | What happens |
   |---|---|
   | Play once | The steps play once per press |
   | Play several times | The steps play a set number of times |
   | Repeat while held | The steps repeat for as long as you hold the button |
   | Repeat until pressed again | Press once to start repeating, again to stop |

5. **Save**, then put the macro on a button under **Buttons** (action
   **Macro**).

## Power & Scroll

![Power & Scroll](screenshots/power-scroll.png)

- **Scroll wheel**: **Tactile** clicks through each notch; **Free spin**
  glides. **Smart reel** switches to free spin by itself when you flick the
  wheel fast, and back when you slow down. **Scroll acceleration** makes fast
  flicks scroll further.
- **Sleep after**: how long the mouse waits without being used before it
  sleeps, from 1 to 15 minutes. Any movement or click wakes it.
- **Low battery warning**: below this level, the mouse dims its lights and
  blinks to tell you to charge it (5% to 25%).
- **About this mouse**: model, connection, serial number, firmware, the
  OpenRazer driver version, the maximum sensitivity, and whether
  input-remapper is active.

## Profiles

![Profiles](screenshots/profiles.png)

A profile holds DPI, polling, lighting, buttons and Hypershift, power and
scroll settings. Macros and lighting presets are shared by every profile.

- Switch profiles here, in the sidebar, with `omarazer profile NAME`, or with
  a key binding.
- **New profile**: give it a name. **Start from the current profile** copies
  the profile you're using; without it, the new profile starts from the
  defaults.
- **Rename** and **Delete** do what they say. The last profile can't be
  deleted.
- **Switch from the keyboard** shows the command to bind to a key in
  `~/.config/hypr/bindings.lua`, for example:

  ```lua
  o.bind("SUPER + ALT + G", "Gaming profile", "omarazer profile Gaming")
  ```

## When the mouse is asleep

A wireless mouse sleeps after its sleep timer runs out, and while asleep it
doesn't answer at all. OmaRazer keeps your changes and puts them on the mouse
as soon as it wakes (move it or click). The login entry does the same:
`omarazer apply --wait 900` waits up to 15 minutes for the mouse to wake
before applying your profile.
