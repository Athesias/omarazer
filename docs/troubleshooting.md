# Troubleshooting

Start with `omarazer status`: if something keeps OmaRazer from reaching the
mouse, it says what and how to fix it (the window shows the same message in a
banner).

- [The banner messages](#the-banner-messages)
- [The mouse is asleep](#the-mouse-is-asleep)
- [Lighting](#lighting)
- [Buttons and macros](#buttons-and-macros)
- [The mouse's own buttons](#the-mouses-own-buttons)
- [Global shortcuts (Discord and others)](#global-shortcuts-discord-and-others)
- [Settings](#settings)
- [Reporting a bug](#reporting-a-bug)

## The banner messages

| Message | Fix |
|---|---|
| **OpenRazer isn't installed** | `omarchy pkg add openrazer-daemon openrazer-driver-dkms` (or `sudo pacman -S openrazer-daemon openrazer-driver-dkms`) |
| **Your user isn't in the openrazer group** | `sudo gpasswd -a $USER openrazer`, then log out and back in |
| **Log out and back in to finish setting up OpenRazer** | You were added to the group, but that only takes effect at the next login |
| **The OpenRazer driver isn't loaded** | Reboot after installing `openrazer-driver-dkms`, or `sudo modprobe razermouse`. After a kernel update, DKMS rebuilds it; if that failed, `sudo dkms autoinstall` shows why. |
| **The OpenRazer daemon isn't running** | `systemctl --user restart openrazer-daemon`. Its log: `journalctl --user -u openrazer-daemon` |
| **No Razer mouse found** | Turn the mouse on, or plug in its cable or wireless dongle. Check it shows up with `lsusb \| grep -i razer`. |

## The mouse is asleep

A wireless mouse sleeps after its sleep timer (Power & Scroll), and doesn't
answer while asleep. Move it or click to wake it. OmaRazer saves changes you
make meanwhile and applies them as soon as it wakes. Commands like
`omarazer dpi` say "The mouse is asleep" and do nothing; `omarazer apply
--wait 60` waits for it.

## Lighting

**The lights changed back after I logged in.** The login entry
(`/etc/xdg/autostart/omarazer-restore.desktop`) applies your profile at
login. Check it's there, and that `omarazer apply --wait 900` works when run
by hand.

**My custom spectrum or wave stopped.** It's played by `omarazer service`.
Check it's running:

```sh
busctl --user status dev.omarazer.Lighting
```

If it isn't, open OmaRazer or run `omarazer apply`; either starts it. It only
runs for a spectrum or wave with your own colors (or to keep driver mode on).

**The Omarchy theme lighting didn't follow a theme change.** With the window
closed, it only follows if **Keep following the theme while OmaRazer is
closed** is on. That installs `~/.config/omarchy/hooks/theme-set.d/omarazer`.
Run `omarazer theme-sync` to update it by hand.

**Colors look washed out.** Turn on **Vivid colors** under the Omarchy theme
effect. Some themes use soft colors that look grey on LEDs.

**Identify LEDs leaves one LED lit.** Move the pointer off the drawing, or
turn the switch off. If the lighting is still wrong, pick the effect again.

## Buttons and macros

**Remaps don't do anything.** Check, in this order:

1. input-remapper is installed and its service is running:
   `systemctl status input-remapper`. Start it with
   `sudo systemctl enable --now input-remapper`.
2. The Buttons page doesn't show an input-remapper error.
3. `omarazer status --json` shows `"remapper": "active"`.
4. `omarazer preset` shows a mapping for the button.
5. input-remapper's own window lists the `OmaRazer` preset for the mouse and
   shows it as injecting.

**Remaps stopped after I unplugged or replugged the mouse.** Switching
between the cable and the wireless dongle changes which input devices the
mouse uses. Run `omarazer apply` (or reopen OmaRazer) to load the preset for
the current connection.

**A button sends the wrong key in another layout.** Remaps send Linux key
codes, which your keyboard layout then interprets, just like a real
keyboard. "Type text" always types as a US keyboard would.

**Learn a button doesn't react.** That button is handled inside the mouse and
sends nothing to Linux. For the trigger, DPI and scroll-mode buttons, turn on
**Let OmaRazer handle them** first.

**A Windows game ignores a mouse button.** Windows only knows five mouse
buttons. Give the button a keyboard key instead; see
[Games](buttons.md#games).

## The mouse's own buttons

**The trigger or DPI button went back to its old job.** The mouse leaves
driver mode when it sleeps, and OmaRazer's service puts it back when it wakes.
Check the service is running (`busctl --user status dev.omarazer.Lighting`).
If not, run `omarazer apply`. You can check the mode with
`busctl --user call org.razer /org/razer/device/<serial> razer.device.misc getDeviceMode`
(`"3:0"` is driver mode). `omarazer status --json` shows the serial.

**I want Sniper mode back.** Turn off **Let OmaRazer handle them**.

## Global shortcuts (Discord and others)

**A Discord keybind doesn't work while Discord is in the background.** On
Hyprland, an app's global shortcut needs a Hyprland binding pointing at it.
See [Global shortcuts on Wayland](buttons.md#global-shortcuts-on-wayland-discord-and-others).

**It worked, then stopped.** Discord withdraws a shortcut whenever its
keybind is edited, re-recorded or removed. Make sure the keybind still exists
in Discord, then:

```sh
hyprctl globalshortcuts | grep discord
grep BindShortcuts ~/.config/discord/logs/discord_utils.log | tail -2
```

`BindShortcuts: 0 shortcut(s)` means Discord currently has none registered.

**"Your desktop hasn't allowed this shortcut yet"** stays in Discord even
when everything works. Hyprland never reports an approval back to apps.

## Settings

**I broke my config.json.** OmaRazer fixes anything it can when it loads the
file (out-of-range values are clamped, missing ones get defaults). If the
file isn't valid JSON at all, OmaRazer can't read it and starts from
defaults, and it replaces the file the next time it saves. Copy the file
somewhere first if you want to repair it by hand.

**Start over completely:**

```sh
rm ~/.config/omarazer/config.json
```

The next start reads the mouse's current settings into a fresh profile.

## Reporting a bug

Please [open an issue](https://github.com/Athesias/omarazer/issues/new?template=bug-report.yml)
with:

- what you did, what you expected, and what happened;
- `omarazer status --json` (the serial number is fine to remove);
- `omarazer preset`, if it's about buttons;
- your mouse model, and `tools/probe-device.sh` output if it isn't the
  Basilisk V3 Pro 35K;
- relevant logs: `journalctl --user -u openrazer-daemon --since "1 hour ago"`
  and, for buttons, `journalctl -u input-remapper --since "1 hour ago"`.
