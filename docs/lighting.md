# Lighting

- [The LEDs](#the-leds)
- [Effects](#effects)
- [Omarchy theme lighting](#omarchy-theme-lighting)
- [Spectrum and wave with your own colors](#spectrum-and-wave-with-your-own-colors)
- [Zones and per-LED colors](#zones-and-per-led-colors)
- [Presets](#presets)
- [Brightness](#brightness)
- [Identify LEDs on hover](#identify-leds-on-hover)
- [From the command line](#from-the-command-line)

## The LEDs

The Basilisk V3 Pro 35K has 13 LEDs in one row of the OpenRazer LED matrix:

| Index | Where |
|---|---|
| 0 | The logo on the palm |
| 1 | The scroll wheel (both strips beside the wheel light together) |
| 2 – 12 | The underglow strip around the base, from the front of the thumb side, around the back, to the front of the right side |

OpenRazer also gives the logo and the wheel their own brightness, which is
why there are three brightness sliders.

## Effects

| Effect | Who plays it | Notes |
|---|---|---|
| Static | The mouse | One color on every LED |
| Omarchy theme | The mouse | A per-LED frame worked out from your theme, or a static color when every LED is the same |
| Spectrum (rainbow) | The mouse | The mouse's built-in effect: fixed colors, fixed speed |
| Spectrum (your colors) | `omarazer service` | Your 2–8 colors at your speed |
| Wave (rainbow) | The mouse | Built in, left to right or right to left |
| Wave (your colors) | `omarazer service` | Your colors travelling along the underglow |
| Zones | The mouse | Wheel, logo and underglow colors |
| Per-LED | The mouse | 13 colors |
| Off | The mouse | All LEDs off |

Effects the mouse plays itself keep going with OmaRazer closed and use no
CPU. Effects with your own colors need OmaRazer's small background service,
because the mouse can't store an animation; see
[Spectrum and wave with your own colors](#spectrum-and-wave-with-your-own-colors).

## Omarchy theme lighting

![Omarchy theme lighting](screenshots/lighting-theme.png)

The mouse takes its colors from the current Omarchy theme
(`~/.local/state/omarchy/current/theme/colors.toml`) and changes along with
it. Three styles:

- **Accent**: the theme's accent color on every LED.
- **Palette**: the theme's colors (its reds, yellows, greens, cyans, blues
  and magentas), sorted by hue and blended around the underglow, with the
  accent on the logo and the wheel.
- **Border gradient**: the gradient of Hyprland's active window border from
  the theme, blended along the underglow. The wheel takes its first color and
  the logo its last.

**Vivid colors** keeps each color's hue but makes it fully bright and more
saturated. Many themes use soft, muted colors that look great on screen but
come out grey and washed out on LEDs; vivid fixes that. Turn it off for the
theme's exact colors.

**Keep following the theme while OmaRazer is closed** installs a small Omarchy
hook, `~/.config/omarchy/hooks/theme-set.d/omarazer`, that runs
`omarazer theme-sync` after every theme change. Without it, the mouse picks up
the new theme the next time OmaRazer runs. Turning the switch off removes the
hook again. Older themes that only have `color0`–`color15` work too.

## Spectrum and wave with your own colors

![A wave with your own colors](screenshots/lighting-wave.png)

Spectrum and wave each have a **Colors** card:

- **Rainbow, on the mouse** uses the mouse's built-in effect.
- **Your colors** plays your own list of 2 to 8 colors. Click a color to edit
  it, **+** to add one, and **×** to remove one. **Start from** fills the list
  with the rainbow, your theme's colors, or your theme's accent.
- **Speed** sets how long one full cycle takes, from 60 seconds to half a
  second.
- **Direction** (wave only): left to right or right to left.

With **Spectrum**, every LED shows the same color, fading from one of your
colors to the next. With **Wave**, the colors travel along the underglow
strip, with the wheel and logo in the middle of it.

### The background service

The mouse can't store a custom animation, so OmaRazer plays it: `omarazer
service` is a small process that sends the mouse a new frame of colors about
20 times a second, and skips frames that look the same as the last one. It:

- starts by itself when you pick your own colors, and at login;
- keeps running after you close the window;
- waits quietly while the mouse sleeps, and picks up again when it wakes;
- exits by itself when you choose another effect (or when nothing else needs
  it; it also keeps the mouse in [driver mode](buttons.md#the-mouses-own-buttons)).

It uses a little CPU (around 2% of one core on the test machine) and a
little more mouse battery than the built-in rainbow. A frame takes about
40 ms to reach a wireless mouse, which is why it aims for 20 frames a second
rather than more.

## Zones and per-LED colors

![Per-LED colors](screenshots/lighting-per-led.png)

**Zones** gives the wheel, the logo and the underglow one color each: pick
the zone, then the color.

**Per-LED** colors each LED separately:

- Click an LED on the drawing to select it; `Ctrl`-click to select more.
- **All**, **Underglow**, **Wheel** and **Logo** select those LEDs at once.
- Pick a color with the color field, type a hex value, or click one of the
  swatches, which come from your Omarchy theme.

## Presets

Every effect except Off has a **Presets** card.

- **Click a preset** to use it. The one matching your current settings is
  highlighted.
- **Save as preset** stores the current settings for that effect under a
  name. Saving under a name you already used for that effect updates it.
- **×** on one of your own presets deletes it. Built-in presets can't be
  deleted.
- Presets are shared by every profile.

Built-in presets:

| Effect | Presets |
|---|---|
| Per-LED | Rainbow, Sunset, Ocean, Fire, Aurora, Two-tone |
| Zones | Ice, Ember, Neon |
| Spectrum and wave | Rainbow on the mouse, Ocean, Fire, Synthwave, Forest, Siren |

A preset only stores what its effect uses: a per-LED preset holds 13 colors,
a wave preset holds the colors, speed and direction, and an Omarchy theme
preset holds the style and the vivid setting.

## Brightness

Three sliders, each 0–100%: **Underglow**, **Logo** and **Scroll wheel**.
They apply to every effect.

## Identify LEDs on hover

Turn on **Identify LEDs on hover** under the drawing and hover an LED: only
that LED lights up on the real mouse, so you can see which is which. Your
lighting comes back when you move off the drawing or turn the switch off.

## From the command line

```sh
omarazer lighting static "#44d17a"
omarazer lighting theme gradient                    # accent, palette or gradient
omarazer lighting spectrum rainbow                  # the mouse's own rainbow
omarazer lighting wave "#ff3fb4,#8a3ffc,#00e5ff" 3  # your colors, 3 s a cycle
omarazer lighting off
omarazer lighting preset                            # list presets
omarazer lighting preset "Aurora"                   # apply one
omarazer theme-sync                                 # re-apply if it follows the theme
```

See the [command line reference](cli.md).
