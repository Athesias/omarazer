# Contributing to OmaRazer

Thanks for helping! OmaRazer is a small project, and every contribution
matters: a bug report, a tested mouse, a translation, a doc fix, or code.

**The contribution we'd most like is support for your mouse.** If you own a
Razer mouse other than the Basilisk V3 Pro 35K (or, later, a mouse from
another brand), see [Adding a device](docs/adding-a-device.md). Even just
running `tools/probe-device.sh` and opening a
[device support request](https://github.com/Athesias/omarazer/issues/new?template=device-support.yml)
gets us most of the way there.

- [Ways to contribute](#ways-to-contribute)
- [Development setup](#development-setup)
- [Making a change](#making-a-change)
- [Code style](#code-style)
- [Pull requests](#pull-requests)
- [Taking screenshots](#taking-screenshots)
- [Code of conduct](#code-of-conduct)

## Ways to contribute

| | |
|---|---|
| **Support a new mouse** | [Adding a device](docs/adding-a-device.md) |
| **Report a bug** | [Bug report](https://github.com/Athesias/omarazer/issues/new?template=bug-report.yml), with `omarazer status --json` and what you did |
| **Suggest a feature** | [Feature request](https://github.com/Athesias/omarazer/issues/new?template=feature-request.yml). Say what you're trying to do, not only the solution. |
| **Improve the docs** | Anything unclear, wrong or missing in `README.md` or `docs/` |
| **Translate** | Add a file next to `src/i18n/en.json` |
| **Fix or build something** | Look for issues labelled `good first issue` or `help wanted`, or open one to talk about your idea |

For anything bigger than a small fix, **please open an issue first**, so we
can agree on the approach before you put time into it.

## Development setup

You need Arch Linux (or Omarchy), Qt 6 and the two services OmaRazer works
with:

```sh
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-wayland qt6-svg \
    openrazer-daemon openrazer-driver-dkms
yay -S input-remapper                         # buttons and macros, from the AUR
sudo gpasswd -a "$USER" openrazer             # then log out and back in
```

Then:

```sh
git clone https://github.com/<you>/omarazer.git
cd omarazer
bin/build            # builds build/omarazer
build/omarazer       # runs it without installing
bin/test             # runs the test suite, offscreen
bin/install          # builds and installs the Arch package
```

Note that `build/omarazer` doesn't start the background service: only the
installed `omarazer` does, so custom spectrum and wave, and keeping driver
mode after sleep, need `bin/install` to try out.

You don't need a mouse to work on most things. The tests run without one,
and OmaRazer runs without one too (with a banner saying so).

[Architecture](docs/architecture.md) explains how the code fits together.
Start there.

## Making a change

1. Fork the repository and create a branch from `main`.
2. Make your change, with tests for any new logic in
   `tests/omarazer_tests.cpp`.
3. Run `bin/test`. Everything must pass.
4. If you changed the interface, try it in both a dark and a light Omarchy
   theme, and include before/after screenshots in the PR.
5. If you changed behavior, update the docs in the same PR:
   - the README;
   - the relevant guide in `docs/`;
   - `src/skill/SKILL.md`, if it changes what an agent should know.
6. Commit with a message that says what changed for the user, like "Let
   the DPI button be remapped".

## Code style

- **C++17 and Qt 6.** Follow the style of the file you're in: 4 spaces,
  braces on the same line, `m_` for members, `const` wherever it fits.
- **Comments say why, not what.** A comment is for the thing a reader can't
  tell from the code: a hardware quirk, a reason for an odd order, a measured
  number.
- **QML** gets every color from `theme` (no hard-coded colors), and every
  user-facing string goes through `qsTr()`.
- **Plain words in the interface.** Say what will happen and what to do, as
  you'd explain it to a friend. Avoid jargon like "invalid", "failed to
  initialize" or "an error occurred".
- **Keep the design rules** in
  [Architecture](docs/architecture.md#design-rules). For example, every change
  goes through `Backend::commit`, and left click is never remapped outside
  Hypershift.
- No new dependencies without talking about it in an issue first.

## Pull requests

The pull request template has a checklist. In short:

- one change per pull request, with a clear description of what and why;
- `bin/test` passes (CI runs it too);
- docs updated;
- screenshots for interface changes;
- for device support: the hardware notes, the probe output, and which
  features you tested on the real mouse.

We review every pull request, usually within a few days. Expect some
questions and suggestions; that's normal and not a judgement. If a pull
request goes quiet, feel free to ping it.

By contributing, you agree that your contribution is licensed under the
project's [MIT license](LICENSE).

## Taking screenshots

The screenshots in `docs/screenshots/` are made with one command:

```sh
tools/screenshots/take.sh
```

It runs OmaRazer offscreen on a private D-Bus, against
`tools/screenshots/fake_openrazer.py`, a stand-in for the OpenRazer daemon
with a made-up mouse. Your real mouse and settings aren't touched, and no
real serial number ends up in a picture. The scenes (which page, which
settings) are in `tools/screenshots/screenshots.cpp`. Colors follow your
current Omarchy theme, or set `THEME_DIR`. Use a dark theme for the
committed screenshots, so they look consistent.

For a new mouse, extend the stand-in daemon with your mouse's answers (its
name, USB ids and LED matrix) and add scenes for it.

## Code of conduct

Be kind and patient. Everyone here is volunteering their time, and many
contributors are new to open source or to the hardware they're working on.
Harassment or personal attacks aren't welcome, and maintainers may remove
comments or contributors who don't respect that.
