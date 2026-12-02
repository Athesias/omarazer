# Razer Basilisk V3 Pro 35K: hardware notes

Everything we've learned about this mouse while building OmaRazer, from
OpenRazer's driver source and from measuring a real one. If you're adding
another mouse, this is the kind of page we'd love you to write for yours; see
[Adding a device](../adding-a-device.md).

Tested with: OpenRazer 3.12.4, input-remapper 2.2.1, firmware v2.50, Linux
7.2, Hyprland 0.56.

## Identity

| | |
|---|---|
| USB vendor | `1532` (Razer) |
| USB products | `00cc` cable, `00cd` HyperSpeed wireless dongle; `00d6` / `00d7` for the Phantom Green Edition |
| OpenRazer name | "Razer Basilisk V3 Pro 35K (Wired)" or "(Wireless)" |
| Maximum DPI | 35,000 |
| Polling | 125 / 500 / 1000 Hz |

It shows up as several input devices, one per USB interface: `input0` is the
mouse itself (buttons and wheel), `input1` and `input2` are keyboard-like
interfaces that Razer uses for its extra keys. With the wireless dongle, the
names are "Razer Razer Basilisk V3 Pro 35K"; over the cable,
"Razer Basilisk V3 Pro 35K". input-remapper groups them under the shortest
name.

## LEDs

OpenRazer reports a matrix of 1 row × 13 columns:

| Column | LED |
|---|---|
| 0 | Logo |
| 1 | Scroll wheel (both strips) |
| 2 – 12 | Underglow, from the front of the thumb side, around the back, to the front of the right side |

- The logo and the wheel also have their own brightness and effect
  interfaces (`razer.device.lighting.logo`, `razer.device.lighting.scroll`);
  the underglow follows the device-wide brightness.
- Effects OpenRazer offers for it: static, spectrum, wave (two directions),
  none, and custom (a frame you send), on the whole mouse and separately on
  the logo and wheel. (No breathing or reactive on this model.)
- A custom frame is `setKeyRow([row, first column, last column, r, g, b, ...])`
  followed by `setCustom()`. Once custom mode is on, further `setKeyRow`
  calls update the LEDs without `setCustom`.
- **Timing**: one `setKeyRow` round trip takes about 40 ms over the wireless
  dongle, so about 20 frames a second is the practical limit for animation.
- A single color on every LED is more reliable as a *static* effect than as a
  custom frame: in our experience the mouse keeps a static color through
  sleep more reliably.

## Buttons

| Button | Linux input (normal mode) | In driver mode |
|---|---|---|
| Left, right | `BTN_LEFT`, `BTN_RIGHT` | Same |
| Wheel click | `BTN_MIDDLE` | Same |
| Wheel up / down | `REL_WHEEL` (and `REL_WHEEL_HI_RES`) | Same |
| Wheel tilt left / right | `REL_HWHEEL` (and `REL_HWHEEL_HI_RES`), repeating while held | Same |
| Forward (front side button) | `BTN_EXTRA` | Same |
| Back (rear side button) | `BTN_SIDE` | Same |
| Multi-function trigger | Nothing (Sniper mode inside the mouse) | `BTN_TASK` (279), with press and release |
| DPI button | Nothing (cycles DPI stages inside the mouse) | Code 283 (`BTN_MOUSE + 11`) |
| Scroll-mode button | Nothing (toggles tactile / free spin inside the mouse) | Code 284 (`BTN_MOUSE + 12`) |

The mouse's input device advertises codes 272 to 284 (`B: KEY=1fff0000 0 0 0 0`
in `/proc/bus/input/devices`), so all of them pass through input-remapper's
forwarding device too.

## Device mode (driver mode)

OpenRazer can switch the mouse between two modes:

| Mode | `device_mode` bytes | Behavior |
|---|---|---|
| Normal (device mode) | `00 00` | The mouse handles the trigger, DPI and scroll-mode buttons itself |
| Driver mode | `03 00` | The mouse sends those buttons to the host as "report 4" codes, which the OpenRazer driver turns into `BTN_TASK`, `BTN_MOUSE + 11` and `BTN_MOUSE + 12` |

- Over D-Bus: `razer.device.misc.setDeviceMode(y 3, y 0)` /
  `getDeviceMode()` (returns `"3:0"`).
- In sysfs: `/sys/bus/hid/drivers/razermouse/<device>/device_mode`, two
  bytes, writable by the `openrazer` group.
- **The mouse resets to normal mode every time it sleeps.** We measured this:
  driver mode set, the mouse slept after its 5-minute timer, and it woke in
  normal mode. Something has to set driver mode again after each wake;
  OmaRazer's window and its background service both do.
- The OpenRazer daemon has its own per-device `driver_mode` option in
  `~/.config/openrazer/razer.conf`, which it applies at startup and after
  screen unlock, but not after the mouse's own sleep, so OmaRazer doesn't
  rely on it.

## Sleep

- The sleep timer (`setIdleTime`) is 60 to 900 seconds.
- While asleep, `getDPIStages` returns no stages and most other calls fail or
  return nothing. OmaRazer uses that to tell sleep apart from a real answer.
- Lighting effects set while awake survive sleep. A custom frame may not,
  which is why the service re-sends `setCustom` every few seconds and
  OmaRazer uses static where it can.

## Things that don't work (yet)

- Polling above 1000 Hz isn't offered.
- OpenRazer doesn't offer a way to set Sniper mode's DPI. In driver mode, the trigger
  sends `BTN_TASK` instead, so a software Sniper mode (lower DPI while held)
  would be possible in a future version.
