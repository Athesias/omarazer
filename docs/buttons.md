# Buttons, Hypershift and macros

- [How remapping works](#how-remapping-works)
- [Remapping a button](#remapping-a-button)
- [Hypershift](#hypershift)
- [The mouse's own buttons](#the-mouses-own-buttons)
- [Raw mouse buttons](#raw-mouse-buttons)
- [Global shortcuts on Wayland (Discord and others)](#global-shortcuts-on-wayland-discord-and-others)
- [Games](#games)
- [Macros](#macros)
- [Learn a button](#learn-a-button)
- [Checking what OmaRazer generated](#checking-what-omarazer-generated)

## How remapping works

OmaRazer doesn't remap buttons itself. It writes your bindings as an
[input-remapper](https://github.com/sezanzeb/input-remapper) preset called
`OmaRazer`, for the mouse's input devices, and asks the input-remapper
service to load it. input-remapper runs as a system service: it takes the
mouse's events before anything else sees them, turns remapped buttons into
what you asked for, and passes everything else through unchanged.

So:

- remaps and macros **work with OmaRazer closed**;
- input-remapper's autoload brings them back **at every login**;
- remaps apply to every app, X11 and Wayland alike;
- a button left on **Default** keeps working exactly as it did.

The preset lives in
`~/.config/input-remapper-2/presets/<mouse name>/OmaRazer.json`. Don't edit it
by hand: OmaRazer rewrites it whenever you change a button. Edit the buttons
in OmaRazer (or in [`config.json`](configuration.md)) instead.

## Remapping a button

![Buttons](screenshots/buttons.png)

Pick a button on the drawing or in the list, choose an action, and **Save**.

| Action | Notes |
|---|---|
| **Default** | What the button does out of the box |
| **Key or shortcut** | Press the keys in the shortcut field, or add them one by one from **or add a key**. `Clear` starts over. |
| **Mouse button** | Left, right, middle, back or forward |
| **Macro** | One of your [macros](#macros) |
| **Type text** | Typed as a US keyboard would: letters, digits and common symbols |
| **Scroll** | Up, down, left or right |
| **Disabled** | The button does nothing |

**Will do** under the editor says in words what the button will do.

**Left click** can't be remapped (it can have a [Hypershift](#hypershift)
action). That way no mistake can leave you without a working click.

### Buttons OmaRazer knows

| Button | Linux input | Notes |
|---|---|---|
| Left button | `BTN_LEFT` | Always left click |
| Right button | `BTN_RIGHT` | |
| Wheel click | `BTN_MIDDLE` | |
| Scroll up / down | Wheel axis (`REL_WHEEL`) | Remapping also silences the high-resolution wheel events for that direction |
| Wheel tilt left / right | Horizontal wheel axis (`REL_HWHEEL`) | |
| Forward (front side button) | `BTN_EXTRA` | |
| Back (rear side button) | `BTN_SIDE` | |
| Multi-function trigger | `BTN_TASK` (code 279) | Only with [Let OmaRazer handle them](#the-mouses-own-buttons) |
| Scroll-mode button | Code 284 | Only with Let OmaRazer handle them |
| DPI button | Code 283 | Only with Let OmaRazer handle them |
| Anything else | Whatever it sends | Added with [Learn a button](#learn-a-button) |

## Hypershift

![Hypershift](screenshots/buttons-hypershift.png)

Hypershift works like it does in Razer Synapse: hold one button, and the
other buttons do something else for as long as it's held. It doubles what a
mouse can do. For example, hold the trigger and the wheel changes the volume.

1. In the **Hypershift** card, pick the **Hypershift button**. Any button you
   can hold works: a side button, the wheel click, right click, a learned
   button, or the multi-function trigger once OmaRazer
   [handles it](#the-mouses-own-buttons). Scroll and tilt directions can't be
   held, so they can't be the Hypershift button.
2. Switch **Editing** to **Hypershift actions**. The list now shows each
   button's Hypershift action.
3. Give buttons their Hypershift action the same way as normal ones.
   **Same as without Hypershift** (the default) means the button keeps its
   usual action while Hypershift is held.

Things to know:

- **The Hypershift button only shifts.** While it's the Hypershift button, its
  own action is set aside. Pick another Hypershift button, or **None**, to
  give it an action again.
- **Left click and the scroll wheel can have Hypershift actions**, even though
  left click can't otherwise be remapped.
- Hypershift actions are saved per profile.

### How it works underneath

Each Hypershift action becomes an input-remapper *combination*: "Hypershift
button + that button". input-remapper always tries longer combinations
first, so while the Hypershift button is held, the Hypershift action wins
over the button's normal remap. The Hypershift button is mapped to `disable`:
its own press is swallowed, but it still counts toward the combinations.
Combinations are set not to release the Hypershift button when they fire, so
apps never see a stray press of it.

## The mouse's own buttons

![The mouse's own buttons](screenshots/buttons-onboard.png)

The Basilisk has three buttons it normally handles by itself, sending nothing
to Linux:

| Button | What it does out of the box |
|---|---|
| **Multi-function trigger** (the paddle at the front of the thumb side) | Sniper mode: drops to a low DPI while you hold it |
| **DPI button** (behind the wheel) | Switches to the next DPI stage |
| **Scroll-mode button** (just behind the wheel) | Switches the wheel between tactile and free spin |

Turn on **Let OmaRazer handle them** at the bottom of the Buttons page, and
OmaRazer puts the mouse in *driver mode*. The mouse then stops doing those
jobs itself and sends the three presses to Linux as ordinary mouse buttons.
Now you can:

- give them any action, like any other button;
- make the trigger your Hypershift button, which suits a hold-down trigger;
- leave them on Default and use them as [raw mouse buttons](#raw-mouse-buttons).

What you give up while it's on: Sniper mode, switching DPI stages with the
button (Space in OmaRazer, or `omarazer dpi next`, still do), and switching
the wheel's mode with the button (Power & Scroll still does).

**The mouse forgets driver mode every time it sleeps.** OmaRazer puts it back
when the mouse wakes: the window does if it's open, and the background
service `omarazer service` does with the window closed. The service starts
when you turn the switch on and at login, and stops when you turn it off.

The setting is per profile, so a "Gaming" profile can take the buttons over
while "Work" leaves them to the mouse.

## Raw mouse buttons

A taken-over button left on **Default** reaches Linux as an extra mouse
button. The list shows its number ("Mouse button 283"):

| Button | Linux code | Hyprland name |
|---|---|---|
| Multi-function trigger | 279 (`BTN_TASK`) | `mouse:279` |
| DPI button | 283 | `mouse:283` |
| Scroll-mode button | 284 | `mouse:284` |

Whether an app can use them depends on the app:

- **Hyprland** can bind them like keys, alone or with modifiers:
  ```lua
  o.bind("mouse:283", "Screenshot", "omarchy-capture-screenshot")
  o.bind("SUPER + mouse:279", "Omarchy menu", { menu = "root" })
  ```
- **Global shortcuts** of apps like Discord go through Hyprland, so they can
  use raw buttons too; see the next section.
- **Windows games (through Wine or Proton) can't.** Windows only knows five
  mouse buttons (left, right, middle, back, forward), so a sixth or later
  button never reaches the game. Give the button a keyboard key instead; see
  [Games](#games).
- **Native Linux apps and games** vary: some accept any mouse button in their
  keybind settings, many only know the first five.

## Global shortcuts on Wayland (Discord and others)

On Wayland, apps can't see your keyboard or mouse while another window has
focus. That's a deliberate security rule. An app that wants a shortcut that
works from anywhere (Discord's mute, OBS's record, a voice chat's
push-to-talk) has to *ask the desktop* for it through the XDG GlobalShortcuts
portal. On Hyprland, there's no pop-up to approve those requests. Instead,
**a registered shortcut does nothing until a Hyprland binding points at it.**

### Example: mute Discord with the DPI button

1. **In OmaRazer**: turn on **Let OmaRazer handle them** and leave the DPI
   button on **Default**. It now sends mouse button 283.
2. **In Discord**: open **Settings → Keybinds** and give **Toggle Mute** a
   keyboard shortcut. Any shortcut will do, such as `Ctrl + Alt + Shift + F12`.
   Hyprland decides what triggers it; the shortcut only makes Discord
   register Toggle Mute with the desktop. (Discord only offers keyboard
   shortcuts this way, so don't record the mouse button here.)
3. **Check it's registered**:
   ```sh
   hyprctl globalshortcuts
   # discord:discord-toggle-mute -> Toggle Mute
   ```
4. **Bind it** in `~/.config/hypr/bindings.lua`:
   ```lua
   o.bind("mouse:283", "Discord: toggle mute", hl.dsp.global("discord:discord-toggle-mute"))
   ```
   Hyprland reloads its config on save; check with `hyprctl configerrors`.

Discord's keybind page keeps showing *"Your desktop hasn't allowed this
shortcut yet"*. That's expected on Hyprland, which never reports an approval
back. What matters is that the shortcut fires.

**If it stops working**, the usual cause is that Discord withdrew the
shortcut: it does that whenever its keybind is edited, re-recorded or
removed. Check that Toggle Mute still has a keybind in Discord and that
`hyprctl globalshortcuts` lists it. Discord's own log,
`~/.config/discord/logs/discord_utils.log`, shows each registration
(`BindShortcuts: 1 shortcut(s)`).

Each global keybind you add in Discord registers its own shortcut, and each
needs its own Hyprland binding. The same steps work for any app that uses the
portal; `hyprctl globalshortcuts` lists their names.

You can also bind a keyboard chord instead of a raw button: give the mouse
button a key or shortcut in OmaRazer, and bind that chord in Hyprland. Keep in
mind that Hyprland then takes that chord from every app.

## Games

A game only needs your buttons while it's the focused window, and focused
input always reaches it. Nothing extra is needed:

- Give a mouse button a **keyboard key** in OmaRazer (for example the side
  buttons as `5` and `6`) and bind that key in the game. This works
  everywhere, including Windows games through Wine and Proton (World of
  Warcraft, for example).
- Don't use chords that Hyprland binds; Hyprland takes those before the game
  sees them. `omarchy menu keybindings --print` lists what's taken.
- Raw buttons past the fifth don't reach Windows games; see
  [Raw mouse buttons](#raw-mouse-buttons).
- Hypershift works in games too, which gives you a second set of keys on the
  same buttons.

## Macros

![Macros](screenshots/macros.png)

A macro is a list of steps:

| Step | What it does |
|---|---|
| Press | Taps a key or mouse button |
| Hold down / Release | Holds a key until a later Release step, for shortcuts like `Ctrl + A` |
| Wait | Pauses, in milliseconds |
| Text | Types text, as a US keyboard would |
| Scroll | Scrolls up, down, left or right |

Record a macro (**Record**, with or without the delays between presses) or
build it step by step, then choose how it plays:

| When pressed | |
|---|---|
| Play once | Once per press |
| Play several times | A set number of times per press |
| Repeat while held | Over and over while the button is held |
| Repeat until pressed again | Press to start, press again to stop |

Put the macro on a button with the **Macro** action. Macros are shared by
every profile. Deleting a macro also removes it from any button (and
Hypershift action) it was on.

Underneath, each macro becomes an input-remapper macro script, such as
`key_down(KEY_LEFTCTRL).key(KEY_A).key_up(KEY_LEFTCTRL).wait(80).key(KEY_DELETE)`.

## Learn a button

**Learn a button…** pauses the remaps for a moment and listens for the next
button you press on the mouse:

- a button that's already in the list gets selected;
- a button OmaRazer didn't know about is added to the list (as "learned"), so
  you can remap it. **Forget button** removes it again.

If nothing happens when you press a button, the mouse handles it internally
and sends nothing to Linux. For the trigger, DPI and scroll-mode buttons,
turn on [Let OmaRazer handle them](#the-mouses-own-buttons) first.

## Checking what OmaRazer generated

```sh
omarazer preset   # exactly what's written to OmaRazer.json
```

input-remapper's own window shows the `OmaRazer` preset too, and is handy for
seeing which events the mouse sends. Don't save changes there, though:
OmaRazer will overwrite them.
